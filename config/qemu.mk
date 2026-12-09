#
# QEMU configuration
#

QEMU ?= qemu-system-i386

# Machine configuration
QEMU_MACHINE ?= pc
QEMU_MEMORY ?= 128M

# Disk image
QEMU_DISK_FORMAT ?= raw
QEMU_DISK_INTERFACE ?= ide

# Debugging
QEMU_DEBUGCON_PORT ?= 0xe9
QEMU_GDB_PORT ?= 1234


# Arguments
QEMU_COMMON_ARGS = \
	-machine $(QEMU_MACHINE) \
	-m $(QEMU_MEMORY) \
	-drive file=$(DISK_IMG),format=$(QEMU_DISK_FORMAT),if=$(QEMU_DISK_INTERFACE),index=0 \
	-boot order=c \
	-no-reboot \
	-no-shutdown

QEMU_DEBUGCON_ARGS = \
	-debugcon stdio \
	-global isa-debugcon.iobase=$(QEMU_DEBUGCON_PORT) \
	-monitor none

# GDB Remote Debugging
QEMU_GDB_ARGS = \
	-S \
	-gdb tcp::$(QEMU_GDB_PORT)
