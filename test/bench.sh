#!/usr/bin/env bash
# Compares this engine with GNU grep and ripgrep on full-line matching.
# usage: test/bench.sh [lines] [runs]      (default: 1000000 lines, 5 runs)
#
# Every tool counts the lines that match in full:
#   ours     $BENCH_BIN PATTERN FILE (default build/release/bench_lines)
#   grep     grep -xcE PATTERN FILE           (LC_ALL=C, byte semantics)
#   rg       rg -xc --no-unicode PATTERN FILE
# Each time is wall-clock for the whole process (start-up, compile, read,
# match), best and median of RUNS. Match counts must agree across tools.
# Patterns stick to syntax all three read the same way: literals, [...],
# [^...], *, +, ?, |, (), {m,n}. A '.' is written as [.] since ours has no
# wildcard.

set -u
cd "$(dirname "$0")/.."
LINES=${1:-1000000}
RUNS=${2:-5}

GREP=$(command -v -p grep)
RG=$(command -v rg || true)
export LC_ALL=C

# built by the Makefile from the same objects as the regex binary;
# `make bench` passes BENCH_BIN, run directly we (re)build the release one
if [ -z "${BENCH_BIN:-}" ]; then
    BENCH_BIN=build/release/bench_lines
    make -s bench-bin >/dev/null || exit 1
fi

DATA=$(mktemp -d)
trap 'rm -rf "$DATA"' EXIT
FILE=$DATA/input.txt

python3 -I - "$LINES" "$FILE" <<'EOF'
import random, sys
n, path = int(sys.argv[1]), sys.argv[2]
rng = random.Random(42)
letters = "abcdefghijklmnopqrstuvwxyz"
def word(lo, hi):
    return "".join(rng.choice(letters) for _ in range(rng.randint(lo, hi)))
gens = [
    lambda: "hello",
    lambda: word(3, 12),
    lambda: word(2, 8) + "ing",
    lambda: rng.choice(["foo", "bar", "baz", "qux"]) + str(rng.randint(0, 99999)),
    lambda: word(3, 8) + "@" + word(3, 8) + "." + rng.choice(["com", "org", "net"]),
    lambda: "".join(rng.choice("ab") for _ in range(rng.randint(5, 20))),
    lambda: word(2, 6) + " " + word(2, 6),
]
with open(path, "w") as f:
    for _ in range(n):
        f.write(rng.choice(gens)() + "\n")
EOF

PATTERNS=(
    'hello'
    '[a-z]*ing'
    '(foo|bar|baz)[0-9]{2,4}'
    '[a-z]*@[a-z]*[.](com|org)'
    '(a|b)*a(a|b){8}'
    '[^ ]*'
)

now_ns() { date +%s%N; }

# time_cmd <cmd...>: prints "best_ms median_ms count"
time_cmd() {
    local times=() out t0 t1
    for _ in $(seq "$RUNS"); do
        t0=$(now_ns)
        out=$("$@" 2>/dev/null)
        t1=$(now_ns)
        times+=($(( (t1 - t0) / 1000000 )))
    done
    local sorted=($(printf '%s\n' "${times[@]}" | sort -n))
    echo "${sorted[0]} ${sorted[$(( RUNS / 2 ))]} ${out:-0}"
}

size=$(du -h "$FILE" | cut -f1)
echo "input: $LINES lines, $size; $RUNS runs each; times in ms (best / median)"
echo
printf '%-28s %-16s %-16s %-16s %s\n' pattern ours grep rg matches
mismatch=0
for p in "${PATTERNS[@]}"; do
    read -r ob om oc <<<"$(time_cmd "$BENCH_BIN" "$p" "$FILE")"
    read -r gb gm gc <<<"$(time_cmd "$GREP" -xcE "$p" "$FILE")"
    if [ -n "$RG" ]; then
        read -r rb rm rc <<<"$(time_cmd "$RG" -xc --no-unicode --no-config "$p" "$FILE")"
        rcol="$rb / $rm"
    else
        rc=$oc; rcol="(not installed)"
    fi
    note=$oc
    if [ "$oc" != "$gc" ] || [ "$oc" != "$rc" ]; then
        note="MISMATCH ours=$oc grep=$gc rg=$rc"
        mismatch=1
    fi
    printf '%-28s %-16s %-16s %-16s %s\n' "$p" "$ob / $om" "$gb / $gm" "$rcol" "$note"
done
exit $mismatch
