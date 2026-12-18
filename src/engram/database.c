#define _POSIX_C_SOURCE 200809L
#include "store.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define APP_ID 1162757970
#define SCHEMA_VERSION 1
#define STRINGIFY_(s) #s
#define STRINGIFY(s) STRINGIFY_(s)

/* Compare the actual DDL, including indexes. Never execute SQL taken
   from an input file. Keep these statements in object name order. */
static const char *const ddl[] = {
    "CREATE TABLE bindings(id INTEGER PRIMARY KEY,name TEXT NOT NULL UNIQUE,"
    "hash BLOB NOT NULL REFERENCES objects(hash),pinned INTEGER NOT NULL CHECK(pinned IN(0,1)),"
    "file TEXT NOT NULL,line INTEGER NOT NULL,col INTEGER NOT NULL,spans BLOB NOT NULL) STRICT",
    "CREATE TABLE history(seq INTEGER PRIMARY KEY,tx INTEGER NOT NULL,"
    "binding INTEGER NOT NULL REFERENCES bindings(id),action TEXT NOT NULL,"
    "before_name TEXT,after_name TEXT NOT NULL,old_hash BLOB REFERENCES objects(hash),"
    "hash BLOB NOT NULL REFERENCES objects(hash)) STRICT",
    "CREATE INDEX history_binding ON history(binding,seq)",
    "CREATE TABLE links(owner INTEGER NOT NULL REFERENCES bindings(id),"
    "slot INTEGER NOT NULL,target INTEGER NOT NULL REFERENCES bindings(id),"
    "PRIMARY KEY(owner,slot)) STRICT",
    "CREATE INDEX links_target ON links(target,owner)",
    "CREATE TABLE objects(hash BLOB PRIMARY KEY CHECK(length(hash)=64),"
    "sig TEXT NOT NULL,body TEXT NOT NULL,ntype INTEGER NOT NULL,nref INTEGER NOT NULL) STRICT",
    "CREATE TABLE refs(owner BLOB NOT NULL REFERENCES objects(hash),"
    "slot INTEGER NOT NULL,target BLOB NOT NULL REFERENCES objects(hash),"
    "PRIMARY KEY(owner,slot)) STRICT",
    "CREATE INDEX refs_target ON refs(target,owner)",
    NULL
};

static char *temporary;

static void sql_error(sqlite3 *db, int rc)
{
    int code = rc & 255;
    if (code == SQLITE_NOMEM || code == SQLITE_INTERRUPT || code == SQLITE_TOOBIG ||
        code == SQLITE_FULL)
        unknown("SQLite resource limit");
    problem("DB_IO", "%s", db ? sqlite3_errmsg(db) : sqlite3_errstr(rc));
}

static void checked(sqlite3 *db, int rc)
{
    if (rc != SQLITE_OK) sql_error(db, rc);
}

static int tick(void *p)
{
    Store *s = p;
    return --s->fuel <= 0;
}

static void abandon(Store *s)
{
    Statement *q;
    if (!s->db) return;
    sqlite3_progress_handler(s->db, 0, NULL, NULL);
    while ((q = sqlite3_next_stmt(s->db, NULL)) != NULL)
        sqlite3_finalize(q);
    if (!sqlite3_get_autocommit(s->db))
        sqlite3_exec(s->db, "ROLLBACK", NULL, NULL, NULL);
    sqlite3_close(s->db);
    s->db = NULL;
}

void abandon_stores(void)
{
    abandon(&world.source);
    abandon(&world.local);
    if (temporary) unlink(temporary);
}

void run_sql(Store *s, const char *sql)
{
    checked(s->db, sqlite3_exec(s->db, sql, NULL, NULL, NULL));
}

Statement *statement(Store *s, const char *sql)
{
    Statement *q = NULL;
    checked(s->db, sqlite3_prepare_v2(s->db, sql, -1, &q, NULL));
    return q;
}

void set_text(Statement *q, int i, const char *text)
{
    checked(sqlite3_db_handle(q), sqlite3_bind_text(q, i, text, -1, SQLITE_TRANSIENT));
}

void set_int(Statement *q, int i, sqlite3_int64 n)
{
    checked(sqlite3_db_handle(q), sqlite3_bind_int64(q, i, n));
}

void set_blob(Statement *q, int i, const void *p, int length)
{
    checked(sqlite3_db_handle(q), sqlite3_bind_blob(q, i, p, length, SQLITE_TRANSIENT));
}

void set_hash(Statement *q, int i, Hash key)
{
    set_blob(q, i, key.bytes, HASH_BYTES);
}

int more(Statement *q)
{
    int rc = sqlite3_step(q);
    if (rc == SQLITE_ROW) return 1;
    if (rc != SQLITE_DONE) sql_error(sqlite3_db_handle(q), rc);
    return 0;
}

void finish(Statement *q)
{
    sqlite3 *db = sqlite3_db_handle(q);
    checked(db, sqlite3_finalize(q));
}

void change(Statement *q)
{
    if (more(q)) problem("DB_IO", "unexpected result from update");
    finish(q);
}

static void storage_type(Statement *q, int col, int wanted)
{
    if (sqlite3_column_type(q, col) != wanted)
        problem("DB_ENCODING", "unexpected SQLite storage class");
}

const char *get_text(Statement *q, int col, int limit)
{
    const unsigned char *p;
    int n;
    char *result;
    storage_type(q, col, SQLITE_TEXT);
    p = sqlite3_column_text(q, col);
    n = sqlite3_column_bytes(q, col);
    if (!p) unknown("SQLite text allocation failed");
    if (n > limit || memchr(p, 0, (size_t)n))
        problem("DB_ENCODING", "oversized text or embedded NUL");
    result = allocate((size_t)n + 1, 1);
    memcpy(result, p, (size_t)n);
    return result;
}

const unsigned char *get_bytes(Statement *q, int col, int limit, int *size)
{
    const void *p;
    unsigned char *result;
    storage_type(q, col, SQLITE_BLOB);
    p = sqlite3_column_blob(q, col);
    *size = sqlite3_column_bytes(q, col);
    if (*size > limit) problem("DB_ENCODING", "oversized byte field");
    if (!p && *size) unknown("SQLite blob allocation failed");
    result = allocate((size_t)*size + 1, 1);
    if (*size) memcpy(result, p, (size_t)*size);
    return result;
}

Hash get_hash(Statement *q, int col)
{
    Hash h;
    const void *p;
    storage_type(q, col, SQLITE_BLOB);
    p = sqlite3_column_blob(q, col);
    if (sqlite3_column_bytes(q, col) != HASH_BYTES)
        problem("DB_ENCODING", "expected a 64-byte content key");
    if (!p) unknown("SQLite hash allocation failed");
    memcpy(h.bytes, p, HASH_BYTES);
    return h;
}

sqlite3_int64 get_int(Statement *q, int col)
{
    storage_type(q, col, SQLITE_INTEGER);
    return sqlite3_column_int64(q, col);
}

int bounded(Statement *q, int col, int min, int max)
{
    sqlite3_int64 n = get_int(q, col);
    if (n < min || n > max) problem("DB_ENCODING", "integer outside field range");
    return (int)n;
}

static sqlite3_int64 scalar_int(Store *s, const char *sql)
{
    Statement *q = statement(s, sql);
    sqlite3_int64 result;
    if (!more(q)) problem("DB_SCHEMA", "missing schema property");
    result = get_int(q, 0);
    finish(q);
    return result;
}

static void schema(Store *s, int fresh)
{
    Statement *q;
    int i = 0;
    if (fresh) {
        for (i = 0; ddl[i]; ++i) run_sql(s, ddl[i]);
        run_sql(s, "PRAGMA application_id=" STRINGIFY(APP_ID));
        run_sql(s, "PRAGMA user_version=" STRINGIFY(SCHEMA_VERSION));
    }
    if (scalar_int(s, "PRAGMA application_id") != APP_ID ||
        scalar_int(s, "PRAGMA user_version") != SCHEMA_VERSION)
        problem("DB_SCHEMA", "expected an Engram v1 file");
    q = statement(s, "SELECT sql FROM main.sqlite_schema WHERE sql IS NOT NULL ORDER BY name");
    i = 0;
    while (more(q)) {
        if (!ddl[i] || !is(ddl[i], get_text(q, 0, 4096)))
            problem("DB_SCHEMA", "unexpected table, index or executable schema object");
        ++i;
    }
    finish(q);
    if (ddl[i]) problem("DB_SCHEMA", "incomplete schema");
    q = statement(s, "PRAGMA journal_mode");
    if (!more(q) || !is(get_text(q, 0, 16), "delete"))
        problem("DB_SCHEMA", "expected a portable rollback journal database");
    finish(q);
}

void open_store(Store *s, const char *path, int writing, int create)
{
    struct stat st;
    const char *actual = path;
    int flags = writing ? SQLITE_OPEN_READWRITE : SQLITE_OPEN_READONLY;
    int rc, fresh = 0;
    s->path = file_name = path;
    def_name = NULL;
    location = NULL;
    world.obligation = "open SQLite file";
    if (!*path || is(path, ":memory:") || !strncmp(path, "file:", 5))
        problem("DB_PATH", "expected a regular file path");
    if (stat(path, &st)) {
        static const char suffix[] = ".engram-XXXXXX";
        char *temp;
        int fd;
        if (errno != ENOENT || !create)
            problem("DB_IO", "cannot open database");
        temp = allocate(strlen(path) + sizeof suffix, 1);
        strcpy(temp, path);
        strcat(temp, suffix);
        fd = mkstemp(temp);
        if (fd < 0) problem("DB_IO", "cannot create database");
        temporary = temp;
        if (close(fd)) problem("DB_IO", "cannot close new file");
        actual = temp;
        fresh = 1;
    } else if (!S_ISREG(st.st_mode)) {
        problem("DB_PATH", "expected a regular database file");
    }
    rc = sqlite3_open_v2(actual, &s->db, flags, NULL);
    checked(s->db, rc);
    checked(s->db, sqlite3_busy_timeout(s->db, 1500));
    checked(s->db, sqlite3_db_config(s->db, SQLITE_DBCONFIG_DEFENSIVE, 1, (int *)NULL));
    checked(s->db, sqlite3_db_config(s->db, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, (int *)NULL));
    sqlite3_limit(s->db, SQLITE_LIMIT_LENGTH, 4 * SOURCE_BYTES);
    sqlite3_limit(s->db, SQLITE_LIMIT_SQL_LENGTH, 65536);
    s->fuel = 50000;
    sqlite3_progress_handler(s->db, 1000, tick, s);
    run_sql(s, "PRAGMA foreign_keys=ON");
    if (writing) run_sql(s, "PRAGMA synchronous=FULL");
    run_sql(s, writing ? "BEGIN IMMEDIATE" : "BEGIN");
    world.obligation = "verify SQLite schema";
    schema(s, fresh);
}

void close_store(Store *s)
{
    int rc;
    world.obligation = "commit checked snapshot";
    run_sql(s, "COMMIT");
    rc = sqlite3_close(s->db);
    checked(s->db, rc);
    s->db = NULL;
    if (s == &world.local && temporary) {
        /* Publish a first commit without replacing a concurrent writer. */
        if (link(temporary, s->path))
            problem("DB_IO", "cannot publish the new database");
        if (unlink(temporary))
            problem("DB_IO", "database published but temporary link remains");
        temporary = NULL;
    }
}

void history(int id, const char *action, const char *before, const char *after,
             const Hash *old, Hash key)
{
    Statement *q;
    if (!world.tx) {
        sqlite3_int64 last = scalar_int(&world.local,
            "SELECT coalesce((SELECT tx FROM history ORDER BY seq DESC LIMIT 1),0)");
        if (last < 0 || last == INT64_MAX)
            problem("DB_HISTORY", "invalid transaction number");
        world.tx = last + 1;
    }
    q = statement(&world.local, "INSERT INTO history"
          "(tx,binding,action,before_name,after_name,old_hash,hash) VALUES(?,?,?,?,?,?,?)");
    set_int(q, 1, world.tx);
    set_int(q, 2, id);
    set_text(q, 3, action);
    if (before) set_text(q, 4, before);
    set_text(q, 5, after);
    if (old) set_hash(q, 6, *old);
    set_hash(q, 7, key);
    change(q);
    ++world.events;
}
