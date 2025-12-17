#!/bin/bash

# Simple test script for FileSandbox

echo "Hello from FileSandbox!"
echo "Current directory: $(pwd)"
echo "User: $(whoami)"
echo "Process ID: $$"
echo "Current time: $(date)"

# Try to list files in current directory
echo ""
echo "Files in current directory:"
ls -la 2>/dev/null || echo "Cannot list files (expected in sandbox)"

# Try to write to a file
echo ""
echo "Attempting to write to test file..."
echo "Test content written at $(date)" > test_output.txt 2>/dev/null && echo "Successfully wrote to test_output.txt" || echo "Cannot write file (expected in sandbox)"

# Try to read the file back
if [ -f test_output.txt ]; then
    echo "File contents:"
    cat test_output.txt
fi

echo ""
echo "Script completed successfully!"