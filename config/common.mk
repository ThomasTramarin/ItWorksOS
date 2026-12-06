#
# ItWorksOS common build configuration
#

Q ?= 

PYTHON ?= python3
HOST_CC ?= gcc

COMMON_CFLAGS := \
	-Wall \
	-Wextra