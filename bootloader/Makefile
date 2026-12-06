#
# ItWorksOS bootloader Makefile
#

BUILD ?= debug

GENERATED_DIR := ../build/$(BUILD)/generated
CONFIG_MK := $(GENERATED_DIR)/config.mk

include $(CONFIG_MK)

ARCH := $(CONFIG_ARCH)

include ../config/common.mk
include ../config/arch/$(ARCH).mk

ASFLAGS = -f bin \
	-I$(ARCH)/ \
	-I$(ARCH)/mbr/ \
	-I$(ARCH)/vbr/ \
	-I$(ARCH)/stage2/


BUILD_DIR := ../build/$(BUILD)/bootloader

MBR_BIN := $(BUILD_DIR)/mbr.bin
VBR_BIN := $(BUILD_DIR)/fat32_vbr.bin
STAGE2_BIN := $(BUILD_DIR)/stage2.bin

.PHONY: all clean cleanall

all: $(MBR_BIN) $(VBR_BIN) $(STAGE2_BIN)


$(MBR_BIN): $(ARCH)/mbr/mbr.asm
	$(Q)mkdir -p $(dir $@)
	$(Q)$(AS) $(ASFLAGS) $< -o $@

$(VBR_BIN): $(ARCH)/vbr/fat32_vbr.asm
	$(Q)mkdir -p $(dir $@)
	$(Q)$(AS) $(ASFLAGS) $< -o $@

$(STAGE2_BIN): $(ARCH)/stage2/stage2.asm
	$(Q)mkdir -p $(dir $@)
	$(Q)$(AS) $(ASFLAGS) $< -o $@

clean:
	$(Q)rm -rf ../../build/$(BUILD)/bootloader

cleanall:
	$(Q)rm -rf ../../build/debug/bootloader
	$(Q)rm -rf ../../build/release/bootloader