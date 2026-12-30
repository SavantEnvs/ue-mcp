#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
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

# Suite 1: known-answer tests of the RFC 6455 frame codec, built by build.sh with normal flags.
BIN="$SRC/codec_selftest"
[ -x "$BIN" ] || { echo "missing $BIN (build.sh must build it)" >&2; emit_ctrf "codec_selftest" 0 1 0; exit 1; }
out="$("$BIN" 2>&1)"; echo "$out"
line="$(printf '%s\n' "$out" | grep -E '^SELFTEST passed=[0-9]+ failed=[0-9]+$' | tail -1)"
if [ -z "$line" ]; then
  echo "no SELFTEST summary printed" >&2
  emit_ctrf "codec_selftest" 0 1 0
  exit 1
fi
p1="$(sed -E 's/.*passed=([0-9]+).*/\1/' <<<"$line")"
f1="$(sed -E 's/.*failed=([0-9]+)$/\1/' <<<"$line")"

# Suite 2: upstream's own offline vitest suites (npm run test:unit and test:multi-editor), with the
# devDependencies build.sh installed from package-lock.json. Not run: tests/integration and tests/live
# (they spawn the server against a real Unreal editor), and two unit files, excluded because they
# cannot pass here whatever the code does:
#  * context-tax.test.ts measures the token cost of an Epic tool catalog that is not in this repo
#    (it fails on an unmodified checkout);
#  * lint-prose.test.ts lints the whole tree, including the integration layer's template files
#    (Dockerfile, workflows), which use the em dashes and words its rules ban.
VJSON="$(mktemp -d)/vitest.json"
[ -x "$SRC/node_modules/.bin/vitest" ] || { echo "missing vitest (build.sh must run npm ci)" >&2; emit_ctrf "vitest" 0 1 0; exit 1; }
# The image's npm cache is read-only for this user, and `npm pack` (package-contents.test.ts) fails on it:
# give the run a scratch cache.
export NPM_CONFIG_CACHE="$(mktemp -d)"
# --retry=2: engine-index.test.ts "notices a cache file written by something else" compares file mtimes
# and fails about one run in three on a fast filesystem, with no change to the code.
"$SRC/node_modules/.bin/vitest" run --retry=2 tests/unit tests/multi-editor \
  --exclude 'tests/unit/context-tax.test.ts' --exclude 'tests/unit/lint-prose.test.ts' \
  --exclude '**/node_modules/**' --exclude 'tests/integration/**' \
  --reporter=json --outputFile="$VJSON" >/dev/null 2>"$VJSON.err"
tail -n 20 "$VJSON.err" >&2
[ -s "$VJSON" ] || { echo "vitest wrote no report" >&2; emit_ctrf "vitest" 0 1 0; exit 1; }
counts="$(node -e '
const d = JSON.parse(require("fs").readFileSync(process.argv[1], "utf8"));
const n = (k) => d[k] || 0;
// A file that failed to load counts as one failure on top of its tests.
const loadFails = d.testResults.filter((f) => f.status === "failed" && !f.assertionResults.some((a) => a.status === "failed")).length;
for (const f of d.testResults) {
  for (const a of f.assertionResults) if (a.status === "failed") console.error("FAILED:", f.name, "|", a.fullName, "|", (a.failureMessages[0] || "").slice(0, 400));
  if (f.status === "failed" && !f.assertionResults.some((a) => a.status === "failed")) console.error("LOAD FAILED:", f.name, (f.message || "").slice(0, 400));
}
console.log(n("numPassedTests"), n("numFailedTests") + loadFails, n("numPendingTests") + n("numTodoTests"));
' "$VJSON")"
read -r p2 f2 s2 <<<"$counts"
echo "vitest: passed=$p2 failed=$f2 skipped=$s2"
[ "$p2" -gt 0 ] || f2=$((f2 + 1))

emit_ctrf "codec_selftest+vitest" $((p1 + p2)) $((f1 + f2)) "$s2"
