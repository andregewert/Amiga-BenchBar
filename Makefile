# Systembar - a taskbar for the Workbench
# Cross build with bebbo's amiga-gcc (m68k-amigaos-gcc) and NDK 3.2.

PREFIX  ?= /opt/amiga
CC      := $(PREFIX)/bin/m68k-amigaos-gcc
STRIP   := $(PREFIX)/bin/m68k-amigaos-strip
CPU     ?= -m68000
B       := build
O       := bin

# shared tools (git submodule): charcheck, docs
DEVKIT  := amiga-devkit
ifeq ($(wildcard $(DEVKIT)/make/charcheck.mk),)
$(error $(DEVKIT) is missing: git submodule update --init)
endif

CFLAGS  := $(CPU) -Os -noixemul -fno-common -Wall -Wextra -Wno-unused-parameter \
           -Wno-pointer-sign -Isrc

# portable modules (also in the host test) and the Amiga ones
CORE    := winlist layout
AMIGA   := main windows draw wbnotify
OBJS    := $(addprefix $(B)/,$(addsuffix .o,$(CORE) $(AMIGA)))
HEADERS := $(wildcard src/*.h)

all: charcheck $(O)/Systembar

$(B)/%.o: src/%.c $(HEADERS)
	@mkdir -p $(B)
	$(CC) $(CFLAGS) -c $< -o $@

$(O)/Systembar: $(OBJS)
	@mkdir -p $(O)
	$(CC) $(CPU) -noixemul -Wl,-u,___stkinit -o $(B)/Systembar.debug $(OBJS)
	$(STRIP) -o $@ $(B)/Systembar.debug

# Amiga sources and texts must be ISO-8859-1 (amiga-devkit/make/charcheck.mk)
LATIN1  := $(wildcard src/*.c src/*.h test/*.c LICENSE Makefile)
include $(DEVKIT)/make/charcheck.mk

# host test of the portable modules
test/hosttest: test/hosttest.c $(addprefix src/,$(addsuffix .c,$(CORE))) $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Isrc -o $@ test/hosttest.c \
		$(addprefix src/,$(addsuffix .c,$(CORE)))

check: test/hosttest
	./test/hosttest

# documentation comments (Doxygen), fails on warnings
include $(DEVKIT)/make/docs.mk
$(eval $(call DOXYGEN_DOCS,docs,Systembar,0.1,src test,$(B)/docs))

clean:
	rm -rf $(B) $(O) test/hosttest

.PHONY: all clean check
