#
# ItWorksOS Kernel Makefile
#

BUILD ?= debug

ifeq ($(filter $(BUILD),debug release),)
    $(error Invalid BUILD='$(BUILD)'. Use debug or release)
endif

GENERATED_DIR := ../build/$(BUILD)/generated
CONFIG_MK := $(GENERATED_DIR)/config.mk

include $(CONFIG_MK)

ARCH := $(CONFIG_ARCH)

include ../config/common.mk
include ../config/arch/$(ARCH).mk

# Toolchain
LIBGCC := $(shell $(CC) -print-libgcc-file-name)

# Source directories
CORE_DIR          := core
MM_DIR            := mm
IRQ_DIR 		  := irq
KLIB_DIR          := klib
DRIVERS_DIR       := drivers
PROCESS_DIR       := process
DEVICE_DIR        := device
LOG_DIR			  := log
TIME_DIR		  := time
CONSOLE_DIR		  := console
STORAGE_DIR		  := storage
SYSCALL_DIR       := syscall
FORMAT_DIR		  := format

INCLUDE_DIR       := include
ARCH_DIR          := arch/$(ARCH)
ARCH_INCLUDE_DIR  := $(ARCH_DIR)/include

BUILD_DIR := ../build/$(BUILD)/kernel

KERNEL_ELF := $(BUILD_DIR)/kernel.elf
KERNEL_BIN := $(BUILD_DIR)/kernel.bin

KERNEL_LDSCRIPT := $(ARCH_DIR)/linker.ld

# Compiler flags
CFLAGS += \
	-std=gnu11 \
	-ffreestanding \
	-nostdlib \
	-fno-builtin \
	-fno-stack-protector \
	-Wall \
	-Wextra \
	-I$(INCLUDE_DIR) \
	-I$(ARCH_INCLUDE_DIR) \
	-I$(GENERATED_DIR) \
	$(ARCH_CFLAGS)

ASFLAGS += $(ARCH_ASFLAGS)
LDFLAGS += $(ARCH_LDFLAGS)

# Build mode flags
ifeq ($(BUILD),debug)
	CFLAGS += -g3 -O0
	ASFLAGS += -g
else ifeq ($(BUILD),release)
	CFLAGS += -O2
endif

# Kernel Entry
KERNEL_ENTRY_SRC := $(ARCH_DIR)/kernel.asm
KERNEL_ENTRY_OBJ := $(BUILD_DIR)/arch/$(ARCH)/kernel.asm.o

# Source Discovery
C_SOURCES := \
	$(shell find \
		$(CORE_DIR) \
		$(MM_DIR) \
		$(IRQ_DIR) \
		$(KLIB_DIR) \
		$(DRIVERS_DIR) \
		$(PROCESS_DIR) \
		$(DEVICE_DIR) \
		$(LOG_DIR) \
		$(FORMAT_DIR) \
		$(TIME_DIR) \
		$(CONSOLE_DIR) \
		$(STORAGE_DIR) \
		$(SYSCALL_DIR) \
		-name '*.c' \
	)

ARCH_C_SOURCES := \
	$(shell find $(ARCH_DIR) \
	-name '*.c' \
	)

ASM_SOURCES := \
	$(shell find $(ARCH_DIR) -name '*.asm' \
		! -name 'kernel.asm')

# Object Files
C_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SOURCES))

ARCH_C_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(ARCH_C_SOURCES))

ASM_OBJECTS := $(patsubst %.asm,$(BUILD_DIR)/%.asm.o,$(ASM_SOURCES))

KERNEL_OBJECTS := $(KERNEL_ENTRY_OBJ) $(C_OBJECTS) $(ARCH_C_OBJECTS) $(ASM_OBJECTS)

.PHONY: all clean cleanall

all: $(KERNEL_BIN)

# Compile kernel entry
$(KERNEL_ENTRY_OBJ): $(KERNEL_ENTRY_SRC)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(AS) $(ASFLAGS) $< -o $@

# Compile C sources
$(BUILD_DIR)/%.o: %.c
	$(Q)mkdir -p $(dir $@)
	$(Q)$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Assemble NASM sources
$(BUILD_DIR)/%.asm.o: %.asm
	$(Q)mkdir -p $(dir $@)
	$(Q)$(AS) $(ASFLAGS) $< -o $@

# Link kernel
$(KERNEL_ELF): $(KERNEL_OBJECTS) $(KERNEL_LDSCRIPT)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(LD) $(LDFLAGS) -T $(KERNEL_LDSCRIPT) \
		-o $@ $(KERNEL_OBJECTS) $(LIBGCC)

ifeq ($(BUILD),release)
	$(Q)$(STRIP) --strip-all $@
endif

# Generate flat binary
$(KERNEL_BIN): $(KERNEL_ELF)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(OBJCOPY) -O binary $< $@

clean:
	$(Q)rm -rf ../build/$(BUILD)/kernel

cleanall:
	$(Q)rm -rf ../build/debug/kernel
	$(Q)rm -rf ../build/release/kernel

# Dependency files
-include $(C_OBJECTS:.o=.d)
-include $(ARCH_C_OBJECTS:.o=.d)