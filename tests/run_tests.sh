#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BASE_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BOOT_COMPILER="$BASE_DIR/bootstrap/vibec-boot"
EXAMPLES_DIR="$BASE_DIR/examples"
EXPECTED_DIR="$BASE_DIR/tests/expected"
TMP_DIR="/tmp/vibe_test_$$"

mkdir -p "$TMP_DIR"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "=========================================="
echo "        Vibe Compiler Test Suite          "
echo "=========================================="

# 1. Build bootstrap compiler
echo "-> Building bootstrap compiler..."
make -C "$BASE_DIR/bootstrap" > /dev/null
echo "   Bootstrap compiler built successfully."

TESTS=("hello" "fibonacci" "factorial" "classes" "arrays" "fizzbuzz" "string_ops")
PASSED=0
FAILED=0

for test in "${TESTS[@]}"; do
    SRC="$EXAMPLES_DIR/$test.vibe"
    EXPECTED="$EXPECTED_DIR/$test.expected"
    C_OUT="$TMP_DIR/$test.c"
    BIN_OUT="$TMP_DIR/$test"
    ACTUAL="$TMP_DIR/$test.actual"

    printf "Testing %-15s ... " "$test.vibe"

    # Step 1: Compile .vibe to .c
    if ! "$BOOT_COMPILER" "$SRC" -o "$C_OUT" 2> "$TMP_DIR/$test.err"; then
        printf "\033[31mFAIL (vibec-boot failed)\033[0m\n"
        cat "$TMP_DIR/$test.err"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Step 2: Compile .c to binary
    if ! gcc -w "$C_OUT" -o "$BIN_OUT" 2> "$TMP_DIR/$test.err"; then
        printf "\033[31mFAIL (gcc failed)\033[0m\n"
        cat "$TMP_DIR/$test.err"
        FAILED=$((FAILED + 1))
        continue
    fi

    # Step 3: Run binary
    "$BIN_OUT" > "$ACTUAL"

    # Step 4: Compare
    if diff -u "$EXPECTED" "$ACTUAL" > /dev/null 2>&1; then
        printf "\033[32mPASS\033[0m\n"
        PASSED=$((PASSED + 1))
    else
        printf "\033[31mFAIL (output mismatch)\033[0m\n"
        diff -u "$EXPECTED" "$ACTUAL" || true
        FAILED=$((FAILED + 1))
    fi
done

echo "------------------------------------------"
echo "Results: $PASSED passed, $FAILED failed"
echo "=========================================="

if [ $FAILED -ne 0 ]; then
    exit 1
fi
exit 0
