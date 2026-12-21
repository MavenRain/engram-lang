#include "report.h"
#include "kernel.h"
#include <string.h>

/* Count bytes in exactly one Unicode scalar. */
size_t utf8_width(const unsigned char *s, size_t n)
{
    unsigned a, b;
    size_t width, i;
    if (!n) return 0;
    a = s[0];
    if (a < 0x80) return 1;
    if (a < 0xc2 || a > 0xf4) return 0;
    width = a < 0xe0 ? 2u : a < 0xf0 ? 3u : 4u;
    if (width > n) return 0;
    b = s[1];
    if ((a == 0xe0 && b < 0xa0) || (a == 0xed && b >= 0xa0) ||
        (a == 0xf0 && b < 0x90) || (a == 0xf4 && b >= 0x90))
        return 0;
    for (i = 1; i < width; ++i)
        if ((s[i] & 0xc0) != 0x80) return 0;
    return width;
}

/* SQLite's string builder requires no database. Use one representation
   for CLI fields, inline reports and MCP content. */
void json_string(sqlite3_str *out, const char *s)
{
    if (s) json_bytes(out, s, strlen(s));
    else sqlite3_str_appendall(out, "null");
}

void json_bytes(sqlite3_str *out, const char *s, size_t n)
{
    const unsigned char *p = (const unsigned char *)s;
    sqlite3_str_appendchar(out, 1, '"');
    while (n) {
        size_t width = utf8_width(p, n);
        if (!width) {
            /* A file path can contain a byte outside UTF-8. */
            sqlite3_str_appendall(out, "\\ufffd");
            width = 1;
        } else if (*p == '"' || *p == '\\') {
            sqlite3_str_appendchar(out, 1, '\\');
            sqlite3_str_appendchar(out, 1, (char)*p);
        } else if (*p == '\n') {
            sqlite3_str_appendall(out, "\\n");
        } else if (*p == '\t') {
            sqlite3_str_appendall(out, "\\t");
        } else if (*p == '\r') {
            sqlite3_str_appendall(out, "\\r");
        } else if (*p < 32) {
            sqlite3_str_appendf(out, "\\u%04x", (unsigned)*p);
        } else {
            sqlite3_str_append(out, (const char *)p, (int)width);
        }
        p += width;
        n -= width;
    }
    sqlite3_str_appendchar(out, 1, '"');
}

static const char *hint(const char *code)
{
    if (is(code, "IO")) return "Check the file path and read permissions.";
    if (is(code, "IO_SIZE")) return "Reduce the input to at most 1048576 bytes.";
    if (is(code, "USAGE")) return "Supply one source file after check --json.";
    if (is(code, "LEX_BYTE"))
        return "Use ASCII guest tokens. Check qualified names and remove unexpected bytes.";
    if (is(code, "LEX_TOKEN")) return "Separate the number and the next name with a space.";
    if (is(code, "LEX_NAT_RANGE"))
        return "Use a decimal Nat from 0 to 18446744073709551615 without extra leading zeros.";
    if (is(code, "PARSE_EXPECT"))
        return "Complete the declaration and close each binder or parenthesized term at the indicated token.";
    if (is(code, "REFUSE_NAME"))
        return "Choose a fresh identifier outside the reserved vocabulary.";
    if (is(code, "NAME_UNKNOWN") || is(code, "REFUSE_REC"))
        return "Check the spelling and declare each dependency first. Use a bounded fold for iteration.";
    if (is(code, "REFUSE_IMPORT"))
        return "Use a checked store import by hash or include earlier declarations in this file.";
    if (is(code, "REFUSE_HOLE") || is(code, "REFUSE_AXIOM"))
        return "Provide a complete term of the declared type, including its evidence.";
    if (is(code, "REFUSE_DESCENT"))
        return "Check the unit and every generator step on all equal observation classes.";
    if (is(code, "ARITY") || is(code, "COVERAGE"))
        return "Supply every operand and both alternatives of a choice. Group nested calls.";
    if (is(code, "TYPE_MISMATCH") || is(code, "TYPE_EXPECT") || is(code, "UNIVERSE"))
        return "Check the declared type and operand order. Give ambiguous terms their own annotation.";
    if (is(code, "DENOMINATOR"))
        return "Use a strictly positive denominator for all permitted inputs.";
    if (is(code, "INDEX_RANGE"))
        return "Choose a zero-based index strictly below the Fin bound.";
    if (!strncmp(code, "ARITH_", 6))
        return "Use a tighter Fin bound and index. Check every intermediate sum or product against the Nat limit.";
    if (!strncmp(code, "PATH_", 5))
        return "Compare the two endpoints after substitution and transport. Supply evidence for every input.";
    if (is(code, "REFUSE_FORMER") || is(code, "REFUSE_HOST") || is(code, "REFUSE_DATA"))
        return "Use guest types from docs/KERNEL.md. Encode alternatives with Sum and records with Prod.";
    if (is(code, "EMPTY_DOMAIN"))
        return "Use absurd only for a proven empty input. Provide a function on every inhabited case.";
    if (is(code, "TRUNC_ELIM"))
        return "Eliminate truncated evidence only into a proposition. Retain any needed witness outside Trunc.";
    if (is(code, "DIM_FORM") || is(code, "DIM_SCOPE"))
        return "Bind the dimension in a line. Use i0, i1, meet or join for path coordinates.";
    if (is(code, "DIM_SORT") || is(code, "DIRECTED_USE"))
        return "Keep exec axes inside a top-level Exec. Use line for a path dimension.";
    if (is(code, "EXEC_END"))
        return "Match the closed budgets at the first and last vertices. Closing keeps the budget.";
    if (is(code, "EXEC_ORDER"))
        return "Consume one token per directed step. Check the source face in reverse order.";
    if (is(code, "EQUIV_INVERSE"))
        return "Check both composites on every input. Each must return that input unchanged.";
    if (is(code, "GLUE_OVERLAP"))
        return "Make the patches agree on every shared vertex, including their equivalences.";
    if (!strncmp(code, "GLUE_", 5))
        return "Pair each endpoint equation with an equivalence into the declared base family.";
    if (is(code, "CELL_ASSOC"))
        return "Check both groupings of the operation on every triple of observations.";
    if (is(code, "CELL_COMMUTE"))
        return "Check both operand orders for a Bag. Use FreeMon when order matters.";
    if (is(code, "CELL_UNIT"))
        return "Check that the unit preserves each observation on both the left and the right.";
    if (is(code, "CELL_DECISION") || is(code, "CELL_RANGE"))
        return "Keep observations in the declared range and compare them by exact equality.";
    if (is(code, "SERIES_BOUNDARY"))
        return "Use zero derivatives at budget zero. Keep the end coefficient separate.";
    if (is(code, "KEY_ZERO"))
        return "Treat a zero vector as a missing key. Supply a nonzero vector to construct Key.";
    if (is(code, "KEY_DYADIC") || is(code, "KEY_SCALE") || is(code, "KEY_RANGE"))
        return "Use bounded dyadic coordinates. Check the scale and signed range in docs/MEMORY.md.";
    if (is(code, "GRAM_NORM"))
        return "Recompute both squared norms from nonzero bounded keys before applying the kernel.";
    if (is(code, "MEMORY_REVISION"))
        return "Select one revision per project and rebuild all rows from that revision.";
    if (is(code, "MEMORY_ORIGIN"))
        return "Use the same site, key and action for every occurrence of one origin.";
    if (is(code, "DISTRIBUTION"))
        return "Normalize over the whole action space. Include the end action in the sum.";
    if (is(code, "NO_SUPPORT"))
        return "Check legality and total mass before emission. Handle zero support separately.";
    if (is(code, "PRIOR"))
        return "Choose a positive rational prior strength. Disable lookup with a zero neighbor count.";
    if (is(code, "BOUND_DECODE") || is(code, "BOUND_VOTE"))
        return "Reduce exact weight sizes. Check numerator and denominator limits after combining votes.";
    if (is(code, "BOUND_FOLD") || is(code, "BOUND_UNFOLD"))
        return "Give a checked finite count or word length within the step bound.";
    if (is(code, "BOUND_DOMAIN"))
        return "Use a smaller finite input table or a fixed symbolic result with scalar observations.";
    if (is(code, "BOUND_CELL") || is(code, "BOUND_SERIES"))
        return "Reduce the alphabet, observation range or text budget to the limits in docs/CELLS.md.";
    if (is(code, "BOUND_RING") || is(code, "BOUND_KEY"))
        return "Choose a supported key width and a power of two large enough for every coordinate.";
    if (is(code, "BOUND_VOCAB") || is(code, "BOUND_MEMORY"))
        return "Use a finite vocabulary with space for end. Check the action and row limits in docs/MEMORY.md.";
    if (is(code, "BOUND_RESULT"))
        return "Return a smaller observable result. Sharing does not reduce the expanded output.";
    if (is(code, "INCONCLUSIVE"))
        return "Reduce the size of the enumeration or intermediate terms. Recheck the full obligation.";
    if (!strncmp(code, "BOUND_", 6))
        return "Check the indicated extent against the finite limits in docs/KERNEL.md.";
    return "Check this operation and its inputs against the formation and computation rules in docs/KERNEL.md.";
}

char *check_json(const CheckReport *r)
{
    static const char *const status[] = {"accepted", "refused", "error", "inconclusive"};
    sqlite3_str *s = sqlite3_str_new(NULL);
    sqlite3_str_appendf(s, "{\"schema\":\"engram-check-v1\",\"ok\":%s,\"status\":\"%s\","
                        "\"counts\":{\"parsed\":%d,\"typed\":%d,\"laws_discharged\":%d},"
                        "\"diagnostics\":[", r->status ? "false" : "true", status[r->status],
                        r->parsed, r->typed, r->laws);
    if (r->status) {
        sqlite3_str_appendall(s, "{\"code\":");
        json_string(s, r->code);
        sqlite3_str_appendall(s, ",\"def\":");
        json_string(s, r->name);
        sqlite3_str_appendall(s, ",\"file\":");
        json_string(s, r->file);
        sqlite3_str_appendf(s, ",\"line\":%u,\"col\":%u,\"message\":", r->line, r->column);
        json_string(s, r->message);
        sqlite3_str_appendall(s, ",\"hint\":");
        json_string(s, hint(r->code));
        sqlite3_str_appendchar(s, 1, '}');
    }
    sqlite3_str_appendall(s, "]}\n");
    return sqlite3_str_finish(s);
}
