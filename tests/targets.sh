#!/bin/sh
# Named targets (TARGETS.md): builds tests/targets.cpp into a disposable directory and runs it
# with different arguments, checking what each run leaves behind. Exits non-zero on the first
# failure.
#
#   sh tests/targets.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
DIR=$(mktemp -d)
trap 'rm -rf "$DIR"' EXIT
cd "$DIR" || exit 1
clang++ -std=c++23 "$HERE/targets.cpp" -o build || exit 1

fail() { echo "FAIL: $*"; exit 1; }
reset() { rm -rf .build bin_a bin_b ./*.txt compile_commands.json; }
has() { grep -qx "$2" "$1" 2>/dev/null || fail "$1 lacks '$2' (has: $(tr '\n' ' ' <"$1" 2>/dev/null))"; }
quiet() { "$@" >log.out 2>&1; }

# 1. No target: everything is built, no target's commands run.
reset
quiet ./build || fail "default build failed"
[ -x .build/bin/bin_a ] && [ -x .build/bin/bin_b ] || fail "default build: binaries missing"
[ ! -e ran.txt ] && [ ! -e order.txt ] || fail "default build ran a target's commands"
has configure.txt "target="

# 2. A named target builds only what it needs, then runs its commands.
reset
quiet ./build only_a || fail "only_a failed"
[ -x .build/bin/bin_a ] || fail "only_a: bin_a missing"
[ ! -e .build/bin/bin_b ] || fail "only_a built bin_b too"
has ran.txt "ran"
grep -q "inputs/b.cpp" compile_commands.json || fail "compile_commands.json lost b.cpp"

# 3. Words after the target, and flags around them, reach configure time.
reset
quiet ./build --verbose only_a release fast --label x -j 2 || fail "words run failed"
has configure.txt "target=only_a"
has configure.txt "words=release,fast"
has configure.txt "verbose=1"
has configure.txt "label=x"

# 4. after(): dependencies first, each target once.
reset
quiet ./build third || fail "third failed"
[ "$(tr '\n' ' ' <order.txt)" = "first second third " ] || fail "order: $(tr '\n' ' ' <order.txt)"

# 5. A failing command stops the build with its exit code; later commands don't run.
reset
quiet ./build fails
code=$?
[ "$code" -eq 3 ] || fail "fails exited $code, not 3"
[ ! -e after.txt ] || fail "a command ran after the failure"

# 6. An unknown target is an error that lists the targets.
reset
quiet ./build nope
[ $? -ne 0 ] || fail "an unknown target succeeded"
grep -q "only_a" log.out || fail "the unknown-target error doesn't list the targets"

# 7. help lists the targets and builds nothing.
reset
quiet ./build help || fail "help failed"
grep -q "after first and second" log.out || fail "help lacks a description"
[ ! -e .build/bin/bin_a ] || fail "help built something"

echo "targets: all 7 cases pass"
