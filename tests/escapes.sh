#!/bin/sh
# Quotes and percent signs pass through the build as text (tests/escapes.cpp): compile_commands.json
# stays valid JSON with a quoted define, and a compiler error quoting "%s" doesn't crash the
# build's logging. Exits non-zero on failure.
#
#   sh tests/escapes.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
DIR=$(mktemp -d)
trap 'rm -rf "$DIR"' EXIT
cd "$DIR" || exit 1
printf '#include <cstdio>\nint main() { std::puts(GREETING); return 0; }\n' >ok.cpp
printf '#include <cstdio>\nint main() { std::printf("%%s %%d\\n", undeclared); return 0; }\n' >broken.cpp
clang++ -std=c++23 "$HERE/escapes.cpp" -o build || exit 1

fail() { echo "FAIL: $*"; exit 1; }
./build >log.out 2>&1 || fail "build failed: $(cat log.out)"
[ "$(.build/bin_ok 2>/dev/null || ./bin_ok 2>/dev/null || find . -name bin_ok -type f -exec {} \;)" = "hello, world" ] || fail "the define didn't reach the compiler intact"
python3 -c "import json,sys; e=json.load(open('compile_commands.json')); sys.exit(0 if '\"hello, world\"' in e[0]['command'] else 1)" ||
	fail "compile_commands.json isn't valid JSON, or lost the define: $(cat compile_commands.json)"

./build broken >log.out 2>&1
status=$?
# A failed task ends the build through RLOG(LL_FATAL): exit(404), which a shell sees as 148.
# A crash in the logging would be 139 (SIGSEGV).
[ "$status" -eq 148 ] || fail "a compile error should fail the build (148), not crash it (exit $status): $(cat log.out)"
grep -q '"%s %d' log.out || fail "the compiler's error wasn't logged as it is: $(cat log.out)"
echo "escapes: ok"
