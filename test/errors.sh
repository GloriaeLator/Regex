#!/usr/bin/env bash
# Hits every error message the regex binary can print.
# usage: test/errors.sh [binary]      (default: build/release/regex)
#
# Not covered: "Memory limit exceeded" (regexcore.c). Only character classes
# use the 1 MiB arena (32 bytes each), and "pattern too long" stops a pattern
# at 1024 tokens, so no pattern can allocate the ~32k classes needed.

set -u
cd "$(dirname "$0")/.."
BIN=${1:-build/release/regex}
[ -x "$BIN" ] || make -s >/dev/null || exit 1

pass=0 fail=0

# expect_err <expected stderr> <args...>
expect_err() {
    local want=$1; shift
    local out err code
    out=$("$BIN" "$@" 2>"${TMPDIR:-/tmp}/regex-err.$$")
    code=$?
    err=$(<"${TMPDIR:-/tmp}/regex-err.$$")
    rm -f "${TMPDIR:-/tmp}/regex-err.$$"
    local label="${1-<no args>}"
    [ ${#label} -gt 22 ] && label="${label:0:12}...(${#label} chars)"
    if [ "$code" -eq 1 ] && [ "$err" = "$want" ] && [ -z "$out" ]; then
        pass=$((pass + 1))
        printf '  ok    %-24s %s\n' "$label" "$want"
    else
        fail=$((fail + 1))
        printf '  FAIL  %-24s want "%s" exit 1, got "%s" exit %d stdout "%s"\n' \
            "$label" "$want" "$err" "$code" "$out"
    fi
}

echo "usage"
expect_err "usage: $BIN <pattern> [input...]"

echo "lexer (parse.c)"
expect_err "empty character class"            '[]'
expect_err "empty character class"            '[^]'
expect_err "invalid range in character class" '[z-a]'
expect_err "missing ']'"                      '[abc'
expect_err "missing ']'"                      '[a-'
expect_err "repetition count too large"       'a{1001}'
expect_err "repetition count too large"       'a{1,1001}'
expect_err "empty repetition count"           'a{}'
expect_err "empty repetition count"           'a{,}'
expect_err "missing '}'"                      'a{2'
expect_err "missing '}'"                      'a{2,3'
expect_err "min repeat is greater than max"   'a{3,2}'

echo "parser (tok_to_nfa.c)"
expect_err "nothing to repeat"                          '*a'
expect_err "nothing to repeat"                          '{2}'
expect_err "nothing to repeat"                          'a|*'
expect_err "nothing to repeat"                          '(*a)'
expect_err "missing operand before '|'"                 '|a'
expect_err "missing operand before '|'"                 'a||b'
expect_err "missing operand before '|'"                 '(|a)'
expect_err "unmatched ')'"                              'a)'
expect_err "unmatched ')'"                              ')'
expect_err "empty group or missing operand before ')'" '()'
expect_err "empty group or missing operand before ')'" '(a|)'
expect_err "unmatched '('"                              '(a'
expect_err "unmatched '('"                              '((a)'
expect_err "empty pattern or missing operand at the end" ''
expect_err "empty pattern or missing operand at the end" 'a|'
expect_err "pattern too long" "$(printf 'a%.0s' $(seq 600))"

echo "+ and ? (same checks as *)"
expect_err "nothing to repeat"                          '+a'
expect_err "nothing to repeat"                          '?a'
expect_err "nothing to repeat"                          'a|+'
expect_err "nothing to repeat"                          '(?)'
expect_err "nothing to repeat"                          '++'
expect_err "missing operand before '|'"                 '(|?)'
expect_err "missing operand before '|'"                 '|+'
expect_err "empty group or missing operand before ')'" '()+'
expect_err "empty group or missing operand before ')'" '(a|)?'
expect_err "unmatched '('"                              '(a+'
expect_err "unmatched ')'"                              'a?)'

echo "size limits (regexcore.c, nfa-to-dfa.c)"
expect_err "Error: Compilation Error, NFA nodes limit exceeded" '(ab){1000}'
expect_err "Error: Compilation Error, DFA states limit exceeded" '(a|b)*a(a|b){10}'

echo
echo "errors: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
