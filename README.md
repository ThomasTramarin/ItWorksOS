# ItWorksOS (IWOS)

A bare-metal kernel for the x86 IA-32 architecture.

> Note: Originally named **ItWorksOnMyHP-OS** as a joke about the classic "it works on my machine", the project was renamed to **ItWorksOS** to reflect its primary goal: learning how operating systems work by building a small one that actually works.

> Note: This project is still under active development.

## Overview

ItWorksOS is an educational operating system kernel developed to explore low-level system software and OS internals from scratch.

## Documentation

Technical documentation for internal subsystems is available in [`docs/`](docs/).

## Prerequisites

- `nasm`
- `i686-elf-gcc`: C cross-compiler
- `i686-elf-ld`: Linker
- `i686-elf-gdb`: GDB for the i686-elf target
- `make`
- `qemu-system-i386`: Emulator
- `python3`

The cross-compiler toolchain is expected to be installed in `$HOME/opt/cross`.

## Configuration

ItWorksOS supports separate build configurations:

- **Debug**: debugging symbols enabled, optimizations disabled.
- **Release**: optimizations enabled, debugging overhead reduced.

Build options are defined in:

- `config/debug.conf`
- `config/release.conf`
- `config/common.mk`
- `config/arch/x86.mk`


## Build & Run

The `iwos` script provides a unified interface for building, running, debugging, and cleaning the project.

```bash
# Clone the repository
git clone https://github.com/ThomasTramarin/ItWorksOS.git
cd ItWorksOS

# Make the build script executable
chmod +x ./iwos

# Build
./iwos build debug
./iwos build release

# Run in QEMU
./iwos run debug
./iwos run release

# Start QEMU paused for GDB
./iwos debug

# Connect GDB to the running QEMU instance (on a separate shell)
./iwos gdb

# Clean a specific build
./iwos clean debug
./iwos clean release

# Clean all build artifacts
./iwos clean
```

Run `./iwos help` to see all available commands.

## Real Machine Testing

ItWorksOS can be tested on real hardware by writing the generated raw disk image directly to a physical storage device, such as a USB flash drive, SD card, or other supported storage device.

Images are generated separately for each build configuration:

- `bin/debug/disk.img`
- `bin/release/disk.img`

> **Warning:** Writing a disk image to a physical device overwrites its existing contents. Make sure you select the correct device.

### Writing to a device (Linux)

First, identify the target device:

```bash
lsblk
```

Then write the selected image:

```bash
# Write the debug image
./iwos flash debug /dev/sdX

# Write the release image
./iwos flash release /dev/sdX
```

Replace `/dev/sdX` with the actual device, not a partition (for example, `/dev/sdb`, not `/dev/sdb1`).
