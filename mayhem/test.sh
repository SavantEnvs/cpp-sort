#!/usr/bin/env bash
#
# mayhem/test.sh — RUN upstream's Catch2/RapidCheck suite (tests/) with ctest, plus the known-answer
# self-test, both built by mayhem/build.sh with normal flags (no sanitizers).
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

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

# 1) Upstream's own suite (tests/, Catch2 + RapidCheck), built by mayhem/build.sh. Every test case is one
# ctest test; its Catch2 output ("All tests passed (N assertions ...)") is what we count as a pass, so a
# neutered binary that exits 0 without running anything produces no result and is counted as failed.
TESTDIR="$SRC/build-mayhem/tests"
LOG="$(mktemp)"
if [ ! -f "$TESTDIR/CTestTestfile.cmake" ]; then
  echo "missing $TESTDIR: mayhem/build.sh should have built the test suite" >&2
  emit_ctrf cpp-sort-ctest 0 1 0; exit 1
fi
ctest --test-dir "$TESTDIR" -j "$(nproc)" -V > "$LOG" 2>&1
total=$(sed -n 's/.*tests passed, [0-9]* tests failed out of \([0-9]*\).*/\1/p' "$LOG" | tail -n1)
total=${total:-0}
ctest_failed=$(grep -c '^ *[0-9]*/[0-9]* Test *#[0-9]*: .*\*\*\*Failed\|Test *#[0-9]*: .*\*\*\*Exception\|Test *#[0-9]*: .*\*\*\*Timeout' "$LOG")
ran_ok=$(grep -c 'All tests passed (' "$LOG")
grep -E 'tests passed|\*\*\*|FAILED|failed' "$LOG" | tail -n 30
failed=$ctest_failed
passed=$ran_ok
# Anything ctest listed that neither passed with Catch2 output nor was reported failed did not really run.
missing=$(( total - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
[ "$total" -eq 0 ] && failed=$(( failed + 1 ))
rm -f "$LOG"

# 2) The additional known-answer self-test (mayhem/selftest.cpp, 31 hard-coded cases).
EXPECTED=31
BIN="$SRC/mayhem-selftest"
if [ -x "$BIN" ]; then
  out="$("$BIN")"; rc=$?
  echo "$out"
  sp=$(printf '%s\n' "$out" | grep -c '^PASS ')
  sf=$(printf '%s\n' "$out" | grep -c '^FAIL ')
  sm=$(( EXPECTED - sp - sf ))
  [ "$sm" -gt 0 ] && sf=$(( sf + sm ))
  [ "$rc" -ne 0 ] && sf=$(( sf + 1 ))
  passed=$(( passed + sp )); failed=$(( failed + sf ))
else
  echo "missing $BIN: mayhem/build.sh should have built it" >&2; failed=$(( failed + 1 ))
fi
emit_ctrf cpp-sort-ctest "$passed" "$failed" 0
