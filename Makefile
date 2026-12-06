#
# ItWorksOS top-level Makefile
#

.DEFAULT_GOAL := all

# Build selection
BUILD ?= debug

ifeq ($(filter $(BUILD),debug release),)
    $(error Invalid BUILD='$(BUILD)'. Use debug or release)
endif

# Configuration
CONFIG_FILE := config/$(BUILD).conf
CONFIG_GENERATOR := tools/genconfig.py

include config/common.mk

BUILD_DIR := build/$(BUILD)
GENERATED_DIR := $(BUILD_DIR)/generated

CONFIG_MK := $(GENERATED_DIR)/config.mk
CONFIG_H := $(GENERATED_DIR)/config.h

-include $(CONFIG_MK)

$(CONFIG_MK) $(CONFIG_H) &: $(CONFIG_FILE) $(CONFIG_GENERATOR)
	@echo "--- [IWOS] Generating $(BUILD) configuration ---"
	$(Q)$(PYTHON) $(CONFIG_GENERATOR) $(CONFIG_FILE) $(GENERATED_DIR)

ARCH := $(CONFIG_ARCH)

# Validate architecture only after config.mk has been loaded
ifneq ($(MAKE_RESTARTS),)
    ifeq ($(ARCH),)
        $(error CONFIG_ARCH is missing from $(CONFIG_FILE))
    endif
endif


ifneq ($(ARCH),)
    include config/arch/$(ARCH).mk
endif

# Output paths
BIN_DIR := bin/$(BUILD)
DISK_IMG := $(BIN_DIR)/disk.img

KERNEL_ELF := $(BUILD_DIR)/kernel/kernel.elf

# Default target
.PHONY: all config tools boot kernel user image clean cleanall run debug gdb

all: image
	@printf "\n--- [IWOS] Build complete ---\n"

config: $(CONFIG_MK) $(CONFIG_H)

boot: config
	@printf "\n--- [IWOS] Building bootloader ---\n"
	$(Q)$(MAKE) -C bootloader BUILD=$(BUILD)

kernel: config
	@printf "\n--- [IWOS] Building kernel ---\n"
	$(Q)$(MAKE) -C kernel BUILD=$(BUILD)

user: config
	@printf "\n--- [IWOS] Building user executables ---\n"
	$(Q)$(MAKE) -C user BUILD=$(BUILD)

tools: config
	@printf "\n--- [IWOS] Building host tools ---\n"
	$(Q)$(MAKE) -C tools/mkimage BUILD=$(BUILD)


image: boot kernel user tools
	@printf "\n--- [IWOS] Creating disk image ---\n"
	$(Q)$(MAKE) -C tools/mkimage BUILD=$(BUILD) image

run: image
	$(Q)qemu-system-i386 -drive file=$(DISK_IMG),format=raw -debugcon stdio

debug: image	
	$(Q)qemu-system-i386 -drive file=$(DISK_IMG),format=raw -s -S -debugcon stdio

gdb: kernel
	$(Q)$(GDB) $(KERNEL_ELF) -x scripts/gdb/.gdbinit

clean:
	$(Q)$(MAKE) -C bootloader BUILD=$(BUILD) clean
	$(Q)$(MAKE) -C kernel BUILD=$(BUILD) clean
	$(Q)$(MAKE) -C user BUILD=$(BUILD) clean
	$(Q)$(MAKE) -C tools/mkimage BUILD=$(BUILD) clean

	$(Q)rm -rf build/$(BUILD) bin/$(BUILD)

	@echo "--- [IWOS] $(BUILD) clean complete ---"

cleanall:
	$(Q)$(MAKE) -C bootloader cleanall
	$(Q)$(MAKE) -C kernel cleanall
	$(Q)$(MAKE) -C user cleanall
	$(Q)$(MAKE) -C tools/mkimage cleanall

	$(Q)rm -rf build bin

	@echo "--- [IWOS] All builds cleaned ---"