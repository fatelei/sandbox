# FileSandbox - Fil-C Inspired Sandbox Toy

A file integrity monitoring sandbox toy inspired by Fil-C, demonstrating secure seccomp sandboxing for file system operations.

## Features

- **File Integrity Monitoring**: Monitor file changes and checksums
- **Seccomp Sandbox**: Strict system call filtering for security
- **Secure File Operations**: Controlled file access and modification
- **Audit Logging**: Track all file operations within the sandbox
- **Resource Limits**: Memory and CPU constraints for monitoring
- **Namespace Isolation**: PID and mount namespaces for isolation

## Project Structure

```
sandboxbox/
├── src/           # Core sandboxing implementation
├── config/        # Configuration files
├── examples/      # Example applications
├── scripts/       # Build and run scripts
└── docs/          # Documentation
```

## Quick Start

```bash
# Build the sandbox toy
make build

# Run a simple command in the sandbox
./scripts/run-sandbox.sh examples/hello.sh

# Run with custom configuration
./scripts/run-sandbox.sh --config config/strict.json examples/hello.sh
```

## Technologies Used

- Linux Namespaces (PID, mount, network, user)
- Seccomp-BPF filters
- cgroups v2
- mount namespaces with overlayfs
- capabilities dropping

## Requirements

- Linux kernel 5.4+ (for full cgroups v2 support)
- GCC compiler
- Make
- libseccomp-dev package

## Installation

```bash
sudo apt-get install libseccomp-dev build-essential  # Ubuntu/Debian
sudo yum install libseccomp-devel gcc make           # CentOS/RHEL
```
