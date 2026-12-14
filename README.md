# REGEX Engine

A small regex engine written in C11.

Most small engines build an NFA out of pointers and run it directly. This one 
compiles the pattern all the way to a **minimized DFA stored as a flat 2D array**, indexed by
*byte classes* computed from the pattern. Matching is then one table lookup per input byte, with
no backtracking. The design is not battle-tested like production engines; it can be faster in some
cases and slower in others. Think of it as a low-level building block that a more complete engine
could be built on.

## Build

Needs `gcc` and `make`.

```sh
make                     # release build  -> build/release/regex
make debug               # -O0 with AddressSanitizer + UBSan -> build/debug/regex
make run ARGS="'a+' aa"  # build, then run with ARGS
make strict              # syntax-only pass with -Wconversion -Wsign-conversion
make clean
make help                # list the targets
```

Every `src/*.c` except `main.c` is treated as part of the engine and linked into both the
`regex` binary and the benchmark driver, so a new source file needs no Makefile edit.

## Usage

```sh
./build/release/regex '<pattern>' [input...]
```

Each input that the pattern matches **in full** is printed on its own line. Inputs that don't
match are skipped. A pattern error is printed to stderr and the program exits with status 1.

```console
$ ./build/release/regex 'colou?r' color colour colr
color
colour

$ ./build/release/regex '(foo|bar|baz)+' foo foobar barbazfoo fo
foo
foobar
barbazfoo

$ ./build/release/regex '[a-z]+@[a-z]+[.](com|org)' alice@example.com bob@site.net
alice@example.com

$ ./build/release/regex '(a|b' x
unmatched '('
```

## Supported syntax

| Syntax | Meaning |
|---|---|
| `a` | the literal byte `a` |
| `ab` | `a` followed by `b` |
| `a\|b` | `a` or `b` |
| `(…)` | grouping |
| `*` | zero or more |
| `+` | one or more |
| `?` | zero or one |
| `{m}` `{m,}` `{,n}` `{m,n}` | repetition; counts go up to 1000 |
| `[abc]` `[a-z0-9]` | character class, with ranges |
| `[^…]` | negated class (any byte not listed) |

Precedence, from tightest to loosest: `* + ? {…}`, then concatenation, then `|`.

Things to know:

- **Full match only.** A pattern must match the entire input, like `grep -x`. `ab` matches `ab`
  but not `xaby`. There are no anchors (`^`, `$`) because none are needed.
- **No escapes and no `.` wildcard.** A `.` is an ordinary character. To match a special
  character literally, put it in a class: `[*]`, `[.]`, `[(]`.
- **Byte-based.** Matching works on bytes; there is no Unicode awareness.
- A `]` can't appear inside a class, and `[]` is an error. A `-` placed last in a class, as in
  `[a-]`, is a literal `-`.

## How it works

```
pattern ->lex/parse -> NFA -> subset construction -> DFA -> minimize -> minimal DFA -> match
```

| Stage | File | What it does |
|---|---|---|
| Lexer | `src/parse.c` | Turns the pattern into tokens; classes become 256-bit bitmaps. |
| Parser → NFA | `src/tok_to_nfa.c` | Inserts implicit concatenation and runs a shunting-yard pass that builds Thompson-style NFA fragments. |
| NFA building blocks | `src/regexcore.c` | Fragment constructors (literal, class, alternation, star, repetition, …) and a fixed 1 MiB arena for class bitmaps. |
| Subset construction | `src/nfa-to-dfa.c` | Groups the 256 byte values into *byte classes* that every NFA edge treats the same way, then turns sets of NFA states (stored as bitsets) into DFA states. |
| Minimization | `src/min-dfa.c` | Moore's partition refinement: splits accepting and non-accepting states until no group can be split further, then rebuilds the table with one state per group. The start state stays at index 0. |
| Matching | `src/match-dfa.c` | Walks `dfa_traversal[state][byte_class[c]]`; a `-1` entry means no match. |

The minimizer keeps the partition as a plain array, `group[state]`. Group ids are numbered in order
of first appearance, so the group holding state 0 is always group 0 and each id is used directly as
the new state's index.

The tables are global, so the engine compiles one pattern at a time.

### Limits

| Limit | Value | Error when exceeded |
|---|---|---|
| NFA nodes | 2048 | `Error: Compilation Error, NFA nodes limit exceeded` |
| DFA states (before minimization) | 1024 | `Error: Compilation Error, DFA states limit exceeded` |
| Pattern length | 1024 tokens | `pattern too long` |
| Repetition count | 1000 | `repetition count too large` |

Some patterns genuinely need an exponential number of DFA states. For example,
`(a|b)*a(a|b){10}` needs about 2¹¹ states, so it fails with the DFA limit even though it is short.

## Tests and benchmarks

```sh
make test                          # checks every error message the binary can print
make test DEBUG=1                  # same, under the sanitizers
make bench                         # 1,000,000 lines, 5 runs
make bench BENCH_ARGS='300000 3'   # lines, runs
```

`make bench` builds the driver `build/release/bench_lines` (`test/bench_lines.c` linked with the
engine) and runs `test/bench.sh`, which generates a random input file and counts full-line matches for a
set of patterns. It times this engine against GNU `grep -xcE` and, if installed, ripgrep
(`rg -xc`). It needs `python3` to generate the input, and it fails if the match counts of the
tools disagree.

## Project layout

```
include/   regexcore.h (NFA/DFA types and tables), parse.h (tokens)
src/       main.c and the pipeline stages listed above
test/      errors.sh, bench.sh, bench_lines.c (benchmark driver)
Makefile
```
