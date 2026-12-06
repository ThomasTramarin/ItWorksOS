#
# ItWorksOS user Makefile
#

BUILD ?= debug

GENERATED_DIR := ../build/$(BUILD)/generated
CONFIG_MK := $(GENERATED_DIR)/config.mk

include $(CONFIG_MK)

ARCH := $(CONFIG_ARCH)

include ../config/common.mk
include ../config/arch/$(ARCH).mk

BUILD_DIR := ../build/$(BUILD)/user

SYSTEM_ASM_SRC := system.asm
SYSTEM_IWBF := $(BUILD_DIR)/system.iwbf

.PHONY: all clean cleanall

ifeq ($(ARCH),x86)

all: $(SYSTEM_IWBF)

$(SYSTEM_IWBF): $(SYSTEM_ASM_SRC)
	$(Q)mkdir -p $(dir $@)
	$(Q)$(AS) -f bin $< -o $@

else

all:
	@echo "No user system image available for architecture $(ARCH)"

endif

clean:
	$(Q)rm -rf ../build/$(BUILD)/user

cleanall:
	$(Q)rm -rf ../build/debug/user
	$(Q)rm -rf ../build/release/user