#!/bin/sh
# Object output paths stay inside the build directory, even for a source outside the working
# directory (tests/paths.cpp). Exits non-zero on failure.
#
#   sh tests/paths.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
DIR=$(mktemp -d)
trap 'rm -rf "$DIR"' EXIT
mkdir -p "$DIR/project" "$DIR/engine"
echo "int main() { return 0; }" >"$DIR/engine/c.cpp"
cd "$DIR/project" || exit 1
clang++ -std=c++23 "$HERE/paths.cpp" -o build || exit 1

fail() { echo "FAIL: $*"; exit 1; }
./build >log.out 2>&1 || fail "build failed: $(cat log.out)"
[ -x .build/bin/bin_c ] || fail "bin_c missing"
stray=$(find "$DIR" -name "*.o" -not -path "$DIR/project/.build/*")
[ -z "$stray" ] || fail "objects outside .build: $stray"
[ -n "$(find .build -name c.o)" ] || fail "c.o not under .build"
echo "paths: ok"
