#!/usr/bin/env bash
#
# mayhem/test.sh — run bx's own Catch2 suite (tests/*-test.cpp), built by mayhem/build.sh.
# The suite asserts values (52M+ REQUIREs over strings, printf, number parsing, math, containers...),
# so a no-op program fails it. Counts come from Catch2's console summary.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"
cd "$SRC"
# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

RUNNER="$SRC/mayhem/build/tests/bx.test"
if [ ! -x "$RUNNER" ]; then
  echo "test runner $RUNNER missing — mayhem/build.sh must build it" >&2
  emit_ctrf "catch2" 0 1 0
  exit 1
fi

log="$(mktemp "${TMPDIR:-/tmp}/bx-test.XXXXXX")"
# Run from tests/ (upstream's debugdir); the suite writes its scratch files under $TMPDIR.
(cd "$SRC/tests" && "$RUNNER") 2>&1 | tee "$log"
rc=${PIPESTATUS[0]}

# Catch2 summary, e.g. "test cases: 781 | 779 passed | 1 failed | 1 skipped"
# or "All tests passed (N assertions in M test cases)".
summary=$(grep -E '^test cases:' "$log" | tail -1)
field() { echo "$summary" | grep -oE "[0-9]+ $1" | grep -oE '^[0-9]+' | head -1; }
if [ -n "$summary" ]; then
  tests=$(echo "$summary" | grep -oE 'test cases: *[0-9]+' | grep -oE '[0-9]+$')
  failed=$(field failed); skipped=$(field skipped)
else
  tests=$(grep -oE 'All tests passed \([0-9]+ assertions? in [0-9]+ test cases?\)' "$log" | grep -oE 'in [0-9]+' | grep -oE '[0-9]+')
fi
rm -f "$log"
tests=${tests:-0}; failed=${failed:-0}; skipped=${skipped:-0}
passed=$(( tests - failed - skipped ))
# A suite that ran nothing, or a runner that failed without reporting a failure, is a failure.
if [ "$tests" -eq 0 ] || { [ "$rc" -ne 0 ] && [ "$failed" -eq 0 ]; }; then
  failed=$(( failed + 1 ))
  [ "$passed" -gt 0 ] || passed=0
fi
emit_ctrf "catch2" "$passed" "$failed" "$skipped"
