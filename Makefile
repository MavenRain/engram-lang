# Engram and the original tcc-wasm kit have separate entry points.
TCC ?= tcc
CC ?= cc
CFLAGS = -std=c99 -Wall -Werror -Isrc
CLANG_FLAGS = -std=c99 -Wall -Wextra -Wswitch-enum -Werror -fsyntax-only -Isrc
FRONT = src/front/base.c src/front/lexer.c src/front/parser.c src/front/front.c src/front/eval.c src/front/check.c src/front/lower.c
TARGET = src/wasm.c
SRC = src/main.c $(FRONT) $(TARGET)
FRONT_TOOL = test/fronttool.c $(filter-out src/front/front.c src/front/lower.c,$(FRONT))
HEADERS = $(wildcard src/*.h src/front/*.h)

ENGRAM = $(addprefix src/engram/,main.c report.c rpc_json.c mcp.c check_http.c syntax.c check.c functions.c \
         observe.c value.c transport.c cube.c path.c execution.c output.c \
         cells.c descent.c series.c history.c gram.c scan.c metric.c examples.c \
         forward.c prediction.c site.c memory.c memory_file.c \
         exact.c law.c decoder_guest.c hole.c decode.c oracle.c answers.c decode_file.c \
         gguf.c model.c records.c instance.c scopes.c freeze.c restore.c facts.c package.c \
         portable.c target.c directory.c bundle.c stock.c suffix.c \
         evidence.c rational_gate.c proof_forward.c proof_decode.c proof_draw.c \
         proof.c stark.c sumcheck.c merkle.c fri.c \
         sha3.c canon.c database.c object.c workspace.c query.c store.c)
SQLITE_LIBS ?= -lsqlite3
LLAMA_FLAGS ?= $(shell pkg-config --cflags llama ggml)
LLAMA_LIBS ?= $(shell pkg-config --libs llama ggml)
SAMPLER = src/engram/consumer.c src/engram/loader.c src/engram/sampler.c \
          src/engram/grammar.c src/engram/http.c src/engram/local.c src/engram/proxy.c
ENGRAM_HEADERS = $(wildcard src/engram/*.h)
ENGRAM_LAWS = weights bounds observations paths families local execution \
              all-maps connections scalars result-edge rationals evidence ranges \
              cells bags indexed-fold duals contexts count-input reindex \
              two-contexts dual-edges cell-families full-table scale index \
              gram rounding memory sites votes d9 decode decode-paths decode-edges sampler bundle stock \
              proof-compile proof-forward proof-decode proof-air format progress session charge

ENGRAM_HASHES = base alpha alias indexed nested support cubical good cells cell-alpha

.PHONY: build check check-clang check-engram clean law-stream
.PHONY: $(addprefix law-,$(ENGRAM_LAWS)) $(addprefix hash-,$(ENGRAM_HASHES))

build: build/langc build/fronttool build/guest/langc build/engram-sampler

# Leave the kit at build/langc. Only this directory exposes the guest as langc.
build/guest/langc: build/engram
	mkdir -p build/guest
	ln -sf ../engram $@

build/engram-sampler: $(ENGRAM) $(SAMPLER) $(ENGRAM_HEADERS)
	mkdir -p build
	$(TCC) $(CFLAGS) -DENGRAM_SAMPLER $(LLAMA_FLAGS) -o $@ $(ENGRAM) $(SAMPLER) $(SQLITE_LIBS) -lm $(LLAMA_LIBS)

build/engram: $(ENGRAM) $(ENGRAM_HEADERS)
	mkdir -p build
	$(TCC) $(CFLAGS) -o $@ $(ENGRAM) $(SQLITE_LIBS) -lm

check-engram: build/guest/langc $(addprefix law-,$(ENGRAM_LAWS)) law-stream $(addprefix hash-,$(ENGRAM_HASHES))
	build/guest/langc fmt --check test/engram/format.expected
	build/guest/langc check --json test/engram/progress.lang
	build/guest/langc eval test/engram/charge.lang observations
	rm -rf build/http
	mkdir -p build/http
	build/guest/langc check-http --example > build/http/request.http
	build/guest/langc check-http < build/http/request.http > build/http/quote.http
	build/guest/langc check-http --simulate-payment < build/http/request.http > build/http/accepted.http
	shasum -a 256 -c test/engram/http/frames.sha256
	build/guest/langc check-http --measure < test/engram/http/events.txt > build/http/measurement.json
	cmp test/engram/http/measurement.json build/http/measurement.json
	rm -rf build/http
	$(CC) $(CLANG_FLAGS) -Wconversion -Wshadow -pedantic $(ENGRAM)
	$(CC) $(filter-out -std=c99,$(CLANG_FLAGS)) -std=c11 -Wconversion -Wshadow -pedantic \
		-DENGRAM_SAMPLER $(LLAMA_FLAGS) src/engram/main.c $(SAMPLER)

$(addprefix law-,$(ENGRAM_LAWS)): law-%: build/engram test/engram/%.lang
	build/engram check test/engram/$*.lang

build/fixture: probe/fixture.c
	mkdir -p build
	$(TCC) -std=c99 -Wall -Werror -o $@ probe/fixture.c

# L8. The fixture is a base above the pack limit. The base reader
# must not refuse it for its size. Expect the profile refusal.
law-stream: build/engram build/fixture test/engram/stream.lang test/engram/stream.expected
	build/engram check test/engram/stream.lang
	rm -f build/stream.gguf build/stream.out
	build/fixture large build/stream.gguf
	-build/engram gguf check build/stream.gguf > build/stream.out 2>&1
	cmp test/engram/stream.expected build/stream.out
	rm -f build/stream.gguf build/stream.out

$(addprefix hash-,$(ENGRAM_HASHES)): hash-%: build/engram test/store/%.lang
	build/engram hash test/store/$*.lang

build/domain.c: domain/domain.lang gen/embed.c
	mkdir -p build
	$(TCC) -run gen/embed.c domain/domain.lang build/domain.c

build/langc: $(SRC) $(HEADERS) build/domain.c
	$(TCC) $(CFLAGS) -o build/langc $(SRC) build/domain.c

build/fronttool: $(FRONT_TOOL) $(HEADERS)
	mkdir -p build
	$(TCC) $(CFLAGS) -o build/fronttool $(FRONT_TOOL)

check-clang: build/domain.c
	$(CC) $(CLANG_FLAGS) $(SRC) build/domain.c
	$(CC) $(CLANG_FLAGS) $(FRONT_TOOL)

check: build/langc build/fronttool check-clang
	sh test/gate.sh
	sh test/review.sh
	build/fronttool

clean:
	rm -rf build
