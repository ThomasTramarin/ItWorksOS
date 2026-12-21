#
# ItWorksOS x86 architecture configuration
#

CROSS_PREFIX := i686-elf

CC      := $(CROSS_PREFIX)-gcc
LD      := $(CROSS_PREFIX)-ld
OBJCOPY := $(CROSS_PREFIX)-objcopy
GDB     := $(CROSS_PREFIX)-gdb
STRIP   := $(CROSS_PREFIX)-strip
NM      := $(CROSS_PREFIX)-nm

AS := nasm

ARCH_CFLAGS := \
	-m32 \
	-march=i686

ARCH_ASFLAGS := \
	-f elf32

ARCH_LDFLAGS := \
	-m elf_i386