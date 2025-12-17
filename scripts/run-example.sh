#!/bin/bash

# Example script demonstrating FileSandbox functionality

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BINARY="$PROJECT_DIR/build/filesandbox"

if [ ! -f "$BINARY" ]; then
    echo "Error: Binary not found at $BINARY"
    echo "Please run: ./scripts/build.sh"
    exit 1
fi

echo "FileSandbox - Fil-C Inspired Sandbox Toy"
echo "=========================================="
echo ""

# Create test directory and files
TEST_DIR="/tmp/filesandbox_test"
echo "Setting up test environment in $TEST_DIR..."

rm -rf "$TEST_DIR"
mkdir -p "$TEST_DIR"
echo "This is a test file" > "$TEST_DIR/test.txt"
echo "Another test file" > "$TEST_DIR/test2.txt"
mkdir -p "$TEST_DIR/subdir"
echo "File in subdirectory" > "$TEST_DIR/subdir/nested.txt"

echo "Test environment created."
echo ""

# Example 1: Basic file listing with sandbox
echo "=== Example 1: Basic file listing with sandbox ==="
echo "Command: $BINARY --path $TEST_DIR ls -la $TEST_DIR"
$BINARY --path "$TEST_DIR" ls -la "$TEST_DIR"
echo ""

# Example 2: File integrity monitoring
echo "=== Example 2: File integrity monitoring ==="
echo "Initializing file monitoring for $TEST_DIR"
$BINARY --init-only --path "$TEST_DIR"

echo "Modifying a file..."
echo "Modified content" > "$TEST_DIR/test.txt"

echo "Checking for changes..."
$BINARY --init-only --path "$TEST_DIR"
echo ""

# Example 3: Real-time monitoring
echo "=== Example 3: Real-time directory monitoring (10 seconds) ==="
echo "Monitoring $TEST_DIR for changes. Try modifying files in another terminal."
echo "Command: $BINARY --watch 10 $TEST_DIR"
$BINARY --watch 10 "$TEST_DIR"
echo ""

# Example 4: Run command with logging
echo "=== Example 4: Run command with logging ==="
LOG_FILE="/tmp/filesandbox_audit.log"
echo "Command: $BINARY --log $LOG_FILE --path $TEST_DIR find $TEST_DIR -type f"
$BINARY --log "$LOG_FILE" --path "$TEST_DIR" find "$TEST_DIR" -type f

if [ -f "$LOG_FILE" ]; then
    echo "Audit log contents:"
    cat "$LOG_FILE"
fi
echo ""

# Example 5: Memory and CPU limits (dry run)
echo "=== Example 5: Show configuration with resource limits ==="
echo "Command: $BINARY --memory 50 --cpu 25 --dry-run echo 'test'"
$BINARY --memory 50 --cpu 25 --dry-run echo 'test'
echo ""

# Cleanup
echo "Cleaning up test environment..."
rm -rf "$TEST_DIR"
rm -f "$LOG_FILE"

echo "Examples completed successfully!"
echo ""
echo "Try running with different options:"
echo "  $BINARY --help"
echo "  $BINARY --path /tmp pwd"
echo "  $BINARY --watch 30 ."