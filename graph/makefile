APP ?= GRAPH
NAME = $(APP)
DESCRIPTION = "Fast graphs and equation tools"
COMPRESSED = YES
ARCHIVED = YES
# Leave native OS text, menu and command pixel-shadow buffers untouched.
BSSHEAP_LOW = 0xD09466
CFLAGS = -Wall -Wextra -Oz
ifeq ($(APP),SOLVE)
CFLAGS += -DBUILD_SOLVE
endif
OBJDIR = obj/$(APP)
include $(shell cedev-config --makefile)
