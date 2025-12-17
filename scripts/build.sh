#!/bin/bash

# Build script for FileSandbox - Fil-C inspired sandbox toy

set -e

echo "Building FileSandbox..."

# Check dependencies
check_dependency() {
    if ! command -v "$1" &> /dev/null; then
        echo "Error: $1 is not installed"
        echo "Please install: $2"
        exit 1
    fi
}

echo "Checking dependencies..."
check_dependency "gcc" "build-essential (Ubuntu/Debian) or gcc (other distros)"
check_dependency "make" "build-essential (Ubuntu/Debian) or make (other distros)"

# Check for libseccomp development headers
echo "Checking for libseccomp..."
if ! pkg-config --exists libseccomp; then
    echo "Error: libseccomp development headers not found"
    echo "Please install: libseccomp-dev (Ubuntu/Debian) or libseccomp-devel (CentOS/RHEL)"
    exit 1
fi

# Check for OpenSSL development headers
echo "Checking for OpenSSL..."
if ! pkg-config --exists openssl; then
    echo "Error: OpenSSL development headers not found"
    echo "Please install: libssl-dev (Ubuntu/Debian) or openssl-devel (CentOS/RHEL)"
    exit 1
fi

# Get compiler and linker flags
SECCOMP_CFLAGS=$(pkg-config --cflags libseccomp)
SECCOMP_LIBS=$(pkg-config --libs libseccomp)
OPENSSL_CFLAGS=$(pkg-config --cflags openssl)
OPENSSL_LIBS=$(pkg-config --libs openssl)

# Update Makefile with the correct flags
sed -i.bak "s/LDFLAGS = -lseccomp/LDFLAGS = $SECCOMP_LIBS $OPENSSL_LIBS/" Makefile
sed -i.bak "s/CFLAGS = -Wall -Wextra -std=c99 -D_GNU_SOURCE/CFLAGS = -Wall -Wextra -std=c99 -D_GNU_SOURCE $SECCOMP_CFLAGS $OPENSSL_CFLAGS/" Makefile

# Build the project
echo "Compiling..."
make clean
make

echo "Build completed successfully!"
echo "Binary: build/filesandbox"
echo ""
echo "Usage examples:"
echo "  ./build/filesandbox --help"
echo "  ./build/filesandbox --path /tmp ls -la"
echo "  ./build/filesandbox --watch 30 /var/log"