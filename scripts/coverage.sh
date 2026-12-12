#!/bin/bash
# Builds with coverage instrumentation and reports which lines of src/ the tests (build/coverage/test/doom_test) execute.
#   ./scripts/coverage.sh
# Prints a summary per file and writes an HTML report to build/coverage/coverage/index.html.
# Fails if the line coverage of src/ is below MIN_LINE_COVERAGE (override with DOOM_MIN_LINE_COVERAGE=NN).
set -euo pipefail
cd "$(dirname "$0")/.."

BUILD_DIR=build/coverage # binaryDir of the coverage preset (CMakePresets.json)
TEST_BINARY="$BUILD_DIR/test/doom_test"
PROFILE_DATA="$BUILD_DIR/coverage.profdata"
# Raise it when coverage goes up, so it cannot silently drop back; never lower it to make a change pass
MIN_LINE_COVERAGE="${DOOM_MIN_LINE_COVERAGE:-80}"
# Only the project's own code counts: not tests, system and Homebrew headers, or src/platform/ (window, input and sound
# need a real screen, keyboard and speakers)
IGNORE_REGEX='(/test/|/src/platform/|/build/|^/opt/|^/usr/|^/Library/|^/Applications/)'

# On macOS the LLVM tools that match Apple Clang live behind xcrun
llvm() {
    if command -v xcrun >/dev/null 2>&1; then
        xcrun "$@"
    else
        "$@"
    fi
}

cmake --preset coverage
cmake --build --preset coverage
rm -f "$BUILD_DIR"/*.profraw "$PROFILE_DATA"

echo "🧪 Tests"
LLVM_PROFILE_FILE="$BUILD_DIR/tests.profraw" "$TEST_BINARY"

echo "📊 Coverage"
llvm llvm-profdata merge -sparse "$BUILD_DIR"/*.profraw -o "$PROFILE_DATA"
REPORT="$(llvm llvm-cov report "$TEST_BINARY" -instr-profile="$PROFILE_DATA" \
    -ignore-filename-regex="$IGNORE_REGEX")"
echo "$REPORT"
llvm llvm-cov show "$TEST_BINARY" -instr-profile="$PROFILE_DATA" \
    -ignore-filename-regex="$IGNORE_REGEX" -format=html -output-dir="$BUILD_DIR/coverage" -show-line-counts-or-regions

echo ""
echo "📊 HTML report: $BUILD_DIR/coverage/index.html"

# TOTAL row: the percentages are regions, functions, lines and branches, in that order; lines is the third
LINE_COVERAGE="$(echo "$REPORT" | awk '/^TOTAL/ {
    n = 0
    for (i = 2; i <= NF; i++) if ($i ~ /%$/ && ++n == 3) { sub(/%$/, "", $i); print $i }
}')"

if [ -z "$LINE_COVERAGE" ]; then
    echo "❌ Could not read the line coverage from the report"
    exit 1
fi

if awk -v actual="$LINE_COVERAGE" -v min="$MIN_LINE_COVERAGE" 'BEGIN { exit !(actual < min) }'; then
    echo "❌ Line coverage ${LINE_COVERAGE}% is below the minimum of ${MIN_LINE_COVERAGE}%"
    exit 1
fi

echo "✅ Line coverage ${LINE_COVERAGE}% (minimum ${MIN_LINE_COVERAGE}%)"
