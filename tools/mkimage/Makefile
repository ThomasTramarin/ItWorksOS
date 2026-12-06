
#
# ItWorksOS mkimage Makefile
#

BUILD ?= debug

include ../../config/common.mk

BUILD_DIR := ../../build/$(BUILD)
MKIMAGE_DIR := $(BUILD_DIR)/tools/mkimage
BIN_DIR := ../../bin/$(BUILD)

MKIMAGE := $(MKIMAGE_DIR)/mkimage
DISK_IMG := $(BIN_DIR)/disk.img

MBR_BIN := $(BUILD_DIR)/bootloader/mbr.bin
VBR_BIN := $(BUILD_DIR)/bootloader/fat32_vbr.bin

DISK_FILES_SRC := ../../config/disk.files
DISK_FILES := $(MKIMAGE_DIR)/disk.files

SRC_FILES := $(wildcard *.c)
OBJ_FILES := $(patsubst %.c,$(MKIMAGE_DIR)/%.o,$(SRC_FILES))

HOST_CC ?= gcc

CFLAGS := \
	-Wall \
	-Wextra

.PHONY: all image clean cleanall

all: $(MKIMAGE)

# Build mkimage
$(MKIMAGE): $(OBJ_FILES)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(HOST_CC) $(OBJ_FILES) -o $@

# Compile source files
$(MKIMAGE_DIR)/%.o: %.c
	$(Q)mkdir -p $(dir $@)
	$(Q)$(HOST_CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Generate build-specific disk.files
$(DISK_FILES): $(DISK_FILES_SRC)
	$(Q)mkdir -p $(dir $@)
	$(Q)sed 's|../../build/|../../build/$(notdir $(BUILD_DIR))/|g' $< > $@

# Create disk image
image: $(MKIMAGE) $(DISK_FILES)
	$(Q)mkdir -p $(BIN_DIR)
	$(Q)$(MKIMAGE) $(MBR_BIN) $(VBR_BIN) $(DISK_IMG) $(DISK_FILES)

# Clean
clean:
	$(Q)rm -rf ../../build/$(BUILD)/tools/mkimage
	$(Q)rm -rf ../../bin/$(BUILD)

cleanall:
	$(Q)rm -rf ../../build/debug/tools/mkimage
	$(Q)rm -rf ../../build/release/tools/mkimage
	$(Q)rm -rf ../../bin/debug
	$(Q)rm -rf ../../bin/release

# Dependencies
-include $(OBJ_FILES:.o=.d)
