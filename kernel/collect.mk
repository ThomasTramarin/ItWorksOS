
#
# Recursive object collector
#

KERNEL_REL_OBJECTS :=

define collect-dir
$(eval obj-y :=)
$(eval subdir-y :=)
$(eval include $(1)/Makefile)
$(eval KERNEL_REL_OBJECTS += $(addprefix $(1)/,$(obj-y)))
$(foreach dir,$(subdir-y),$(call collect-dir,$(1)/$(dir)))
endef

$(foreach dir,$(KERNEL_SUBDIRS),$(call collect-dir,$(dir)))
