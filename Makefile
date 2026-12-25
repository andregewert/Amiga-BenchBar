# BenchBar - a taskbar for the Workbench, and AppDb, its database of applications
# Cross build with bebbo's amiga-gcc (m68k-amigaos-gcc) and NDK 3.2.

PREFIX  ?= /opt/amiga
CC      := $(PREFIX)/bin/m68k-amigaos-gcc
STRIP   := $(PREFIX)/bin/m68k-amigaos-strip
CPU     ?= -m68000
B       := build
O       := bin

# shared tools (git submodule): catalogs, charcheck, docs
DEVKIT  := amiga-devkit
ifeq ($(wildcard $(DEVKIT)/make/charcheck.mk),)
$(error $(DEVKIT) is missing: git submodule update --init)
endif
CATCOMP := $(DEVKIT)/tools/catcomp.py

CFLAGS  := $(CPU) -Os -noixemul -fno-common -Wall -Wextra -Wno-unused-parameter \
           -Wno-pointer-sign -Icommon -Iappdb/include
LDFLAGS := $(CPU) -noixemul -Wl,-u,___stkinit

# portable modules (also in the host test) and the Amiga ones
CORE    := winlist layout startmenu appmatch image settings
AMIGA   := main windows draw menu icons prefsfile wbnotify
OBJS    := $(addprefix $(B)/bar/,$(addsuffix .o,$(CORE) $(AMIGA) locale appdb_client))

# the same for AppDb
DBCORE  := desktop packlist
DBAMIGA := main scan launch rexx
DBOBJS  := $(addprefix $(B)/appdb/,$(addsuffix .o,$(DBCORE) $(DBAMIGA) locale appdb_client))

HEADERS := $(wildcard src/*.h common/*.h appdb/src/*.h appdb/include/*.h) \
           src/messages.h appdb/src/messages.h

# translations: catalogs/<language>.ct -> bin/Catalogs/<language>/<program>.catalog
CATALOGS := $(foreach l,$(basename $(notdir $(wildcard catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard appdb/catalogs/*.ct))),$(O)/Catalogs/$(l)/AppDb.catalog)
EXAMPLES := $(wildcard appdb/examples/*.desktop)

all: charcheck $(O)/BenchBar $(O)/AppDb $(CATALOGS) $(patsubst appdb/examples/%,$(O)/Applications/%,$(EXAMPLES))

# the built-in strings; messages.h is in git, so building needs no Python as
# long as the .cd is not changed
src/messages.h: catalogs/BenchBar.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

appdb/src/messages.h: appdb/catalogs/AppDb.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

$(O)/Catalogs/%/BenchBar.catalog: catalogs/%.ct catalogs/BenchBar.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog catalogs/BenchBar.cd $< $@

$(O)/Catalogs/%/AppDb.catalog: appdb/catalogs/%.ct appdb/catalogs/AppDb.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog appdb/catalogs/AppDb.cd $< $@

$(O)/Applications/%: appdb/examples/%
	@mkdir -p $(dir $@)
	cp $< $@

# common/ and the client are compiled for each program, with its own messages.h
BARCC   = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Isrc -DCATALOG_NAME='"BenchBar.catalog"' -c $< -o $@
DBCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iappdb/src -DCATALOG_NAME='"AppDb.catalog"' -c $< -o $@

$(B)/bar/%.o: src/%.c $(HEADERS)
	$(BARCC)
$(B)/bar/%.o: common/%.c $(HEADERS)
	$(BARCC)
$(B)/bar/%.o: appdb/client/%.c $(HEADERS)
	$(BARCC)
$(B)/appdb/%.o: appdb/src/%.c $(HEADERS)
	$(DBCC)
$(B)/appdb/%.o: common/%.c $(HEADERS)
	$(DBCC)
$(B)/appdb/%.o: appdb/client/%.c $(HEADERS)
	$(DBCC)

$(O)/BenchBar: $(OBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/BenchBar.debug $(OBJS)
	$(STRIP) -o $@ $(B)/BenchBar.debug

$(O)/AppDb: $(DBOBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/AppDb.debug $(DBOBJS)
	$(STRIP) -o $@ $(B)/AppDb.debug

# Amiga sources and texts must be ISO-8859-1 (amiga-devkit/make/charcheck.mk)
LATIN1  := $(wildcard src/*.[ch] common/*.[ch] test/*.c catalogs/* appdb/*/*.[ch] \
           appdb/catalogs/* appdb/examples/* LICENSE Makefile)
include $(DEVKIT)/make/charcheck.mk

# host tests of the portable modules
test/hosttest: test/hosttest.c $(addprefix src/,$(addsuffix .c,$(CORE))) $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Isrc -Iappdb/include -o $@ test/hosttest.c \
		$(addprefix src/,$(addsuffix .c,$(CORE)))

test/appdbtest: appdb/test/appdbtest.c $(addprefix appdb/src/,$(addsuffix .c,$(DBCORE))) $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iappdb/src -Iappdb/include -o $@ \
		appdb/test/appdbtest.c $(addprefix appdb/src/,$(addsuffix .c,$(DBCORE)))

check: test/hosttest test/appdbtest
	./test/hosttest
	./test/appdbtest $(EXAMPLES)

# documentation comments (Doxygen), fails on warnings
include $(DEVKIT)/make/docs.mk
$(eval $(call DOXYGEN_DOCS,docs,BenchBar,0.1,src common test,$(B)/docs))
$(eval $(call DOXYGEN_DOCS,docs-appdb,AppDb,0.1,appdb/include appdb/client appdb/src appdb/test,$(B)/docs-appdb))

clean:
	rm -rf $(B) $(O) test/hosttest test/appdbtest

.PHONY: all clean check
