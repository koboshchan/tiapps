APP ?= GRAPH
NAME = $(APP)
DESCRIPTION = "Fast graphs and equation tools"
COMPRESSED = NO
ARCHIVED = YES
CFLAGS = -Wall -Wextra -Oz
ifeq ($(APP),SOLVE)
CFLAGS += -DBUILD_SOLVE
endif
OBJDIR = obj/$(APP)
include $(shell cedev-config --makefile)
