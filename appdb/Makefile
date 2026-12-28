# AppDb - the database of the installed programs, with AppDbEditor, AppRun and AppScan
# Cross build with bebbo's amiga-gcc (m68k-amigaos-gcc) and NDK 3.2.
#
# Needs nothing outside of this drawer but amiga-devkit. Another project that has AppDb
# in a drawer builds it along with
#   $(MAKE) -C appdb B=../build/appdb O=../bin DEVKIT=../amiga-devkit

PREFIX  ?= /opt/amiga
CC      := $(PREFIX)/bin/m68k-amigaos-gcc
STRIP   := $(PREFIX)/bin/m68k-amigaos-strip
CPU     ?= -m68000
B       := build
O       := bin

# shared tools: catalogs, natural sorting, charcheck, docs
DEVKIT  := $(if $(wildcard amiga-devkit/make/charcheck.mk),amiga-devkit,../amiga-devkit)
ifeq ($(wildcard $(DEVKIT)/make/charcheck.mk),)
$(error amiga-devkit is missing: git submodule update --init)
endif
CATCOMP := $(DEVKIT)/tools/catcomp.py
MKGUIDE := $(DEVKIT)/tools/mkguide.py

CFLAGS  := $(CPU) -Os -noixemul -fno-common -Wall -Wextra -Wno-unused-parameter \
           -Wno-pointer-sign -Icommon -Iinclude -I$(DEVKIT)/src
LDFLAGS := $(CPU) -noixemul -Wl,-u,___stkinit

# the programs: drawer with main.c, messages.h and catalogs/, and the modules
PROGRAMS := AppDb AppDbEditor AppRun AppScan
AppDb_DIR       := src
AppDb_MODULES   := desktop packlist deskfile main scan launch rexx deskio quick natsort locale appdb_client
AppDbEditor_DIR := editor
AppDbEditor_MODULES := main entries editwin search drops ui progscan known deskfile deskio deskprog desktop natsort locale
AppRun_DIR      := shell
AppRun_MODULES  := main lookup deskfile deskio deskprog desktop locale appdb_client
AppScan_DIR     := appscan
AppScan_MODULES := main progscan known deskfile deskio deskprog desktop natsort locale

MESSAGES := $(foreach p,$(PROGRAMS),$($(p)_DIR)/messages.h)
HEADERS  := $(sort $(wildcard */*.h) $(MESSAGES)) $(DEVKIT)/src/natsort.h
catalogs_of = $(if $(filter src,$($(1)_DIR)),catalogs,$($(1)_DIR)/catalogs)
CATALOGS := $(foreach p,$(PROGRAMS),$(foreach l,$(basename $(notdir $(wildcard $(call catalogs_of,$(p))/*.ct))),$(O)/Catalogs/$(l)/$(p).catalog))
EXAMPLES := $(wildcard examples/*.desktop)

all: charcheck namecheck $(addprefix $(O)/,$(PROGRAMS) KnownPrograms AppList Applications/AppDbEditor.desktop) \
     $(patsubst examples/%,$(O)/Applications/%,$(EXAMPLES)) $(CATALOGS)

# is each program really the one its file is called?
namecheck: $(addprefix $(O)/,$(PROGRAMS))
	@for f in $^; do \
		grep -aqF "\$$VER: $${f##*/} " $$f || { echo "$$f is another program"; exit 1; }; done

# Each program compiles its modules itself, with its own messages.h: $(1) program,
# $(2) module, $(3) source. The drawer of the program comes before src/.
define OBJECT
$(B)/$(1)/$(2).o: $(3) $(HEADERS)
	@mkdir -p $$(@D); echo "CC $$<"; $$(CC) $$(CFLAGS) -I$($(1)_DIR) -Isrc -DCATALOG_NAME='"$(1).catalog"' -c $$< -o $$@

endef

# $(1) program. messages.h is in git, so building needs no Python as long as the .cd is
# not changed
define PROGRAM
$(foreach m,$($(1)_MODULES),$(call OBJECT,$(1),$(m),$(firstword $(wildcard $(addsuffix /$(m).c,$($(1)_DIR) src common client $(DEVKIT)/src)))))
$(O)/$(1): $(patsubst %,$(B)/$(1)/%.o,$($(1)_MODULES))
	@mkdir -p $$(@D)
	$$(CC) $$(LDFLAGS) -o $(B)/$(1).debug $$^
	$$(STRIP) -o $$@ $(B)/$(1).debug

$($(1)_DIR)/messages.h: $(call catalogs_of,$(1))/$(1).cd $$(CATCOMP)
	python3 $$(CATCOMP) header $$< $$@ DEFINE_STRINGS

$(O)/Catalogs/%/$(1).catalog: $(call catalogs_of,$(1))/%.ct $(call catalogs_of,$(1))/$(1).cd $$(CATCOMP)
	@mkdir -p $$(@D)
	python3 $$(CATCOMP) catalog $(call catalogs_of,$(1))/$(1).cd $$< $$@
endef
$(foreach p,$(PROGRAMS),$(eval $(call PROGRAM,$(p))))

$(O)/KnownPrograms: appscan/KnownPrograms
	@mkdir -p $(@D)
	cp $< $@

$(O)/Applications/AppDbEditor.desktop: editor/AppDbEditor.desktop
	@mkdir -p $(@D)
	cp $< $@

$(O)/Applications/%: examples/%
	@mkdir -p $(@D)
	cp $< $@

# the example for appdb.h
$(O)/AppList: client/example/AppList.c client/appdb_client.c $(wildcard include/*.h)
	@mkdir -p $(@D) $(B)
	$(CC) $(CFLAGS) -o $(B)/AppList.debug client/example/AppList.c client/appdb_client.c
	$(STRIP) -o $@ $(B)/AppList.debug

# Amiga sources and texts must be ISO-8859-1 (amiga-devkit/make/charcheck.mk)
LATIN1  := $(wildcard */*.[ch] client/example/* catalogs/* */catalogs/* examples/* editor/*.desktop) appscan/KnownPrograms LICENSE Makefile
include $(DEVKIT)/make/charcheck.mk

# host tests of the portable modules; DESKTOPS are more desktop files to check
HOSTCC  := cc -g -Wall -Wextra -fsanitize=address,undefined -Isrc -Ishell -Iinclude -I$(DEVKIT)/src
APPDBTEST    := test/appdbtest.c shell/lookup.c src/desktop.c src/packlist.c src/deskfile.c $(DEVKIT)/src/natsort.c
DESKFILETEST := test/deskfiletest.c src/known.c src/deskfile.c src/desktop.c
NATSORTTEST  := $(DEVKIT)/src/natsort_test.c $(DEVKIT)/src/natsort.c
DESKTOPS :=

$(B)/test/appdbtest: $(APPDBTEST) $(HEADERS)
	@mkdir -p $(@D)
	$(HOSTCC) -o $@ $(APPDBTEST)
$(B)/test/deskfiletest: $(DESKFILETEST) $(HEADERS)
	@mkdir -p $(@D)
	$(HOSTCC) -o $@ $(DESKFILETEST)
$(B)/test/natsorttest: $(NATSORTTEST) $(HEADERS)
	@mkdir -p $(@D)
	$(HOSTCC) -o $@ $(NATSORTTEST)

check: $(addprefix $(B)/test/,natsorttest deskfiletest appdbtest)
	$(B)/test/natsorttest
	$(B)/test/deskfiletest appscan/KnownPrograms
	$(B)/test/appdbtest $(EXAMPLES) editor/AppDbEditor.desktop $(DESKTOPS)

# documentation comments (Doxygen), fails on warnings
include $(DEVKIT)/make/docs.mk
$(eval $(call DOXYGEN_DOCS,docs-appdb,AppDb,0.1,include client src common test,$(B)/docs-appdb))
$(eval $(call DOXYGEN_DOCS,docs-editor,AppDbEditor,0.1,editor,$(B)/docs-editor))
$(eval $(call DOXYGEN_DOCS,docs-apprun,AppRun,0.1,shell,$(B)/docs-apprun))
$(eval $(call DOXYGEN_DOCS,docs-appscan,AppScan,0.1,appscan,$(B)/docs-appscan))
docs: docs-appdb docs-editor docs-apprun docs-appscan

# the format of the desktop files, for developers
guide: $(B)/DesktopEntries.guide
$(B)/DesktopEntries.guide: docs/DesktopEntries.md $(MKGUIDE)
	@mkdir -p $(@D)
	python3 $(MKGUIDE) $@ "0.1 (25.12.2026)" docs/DesktopEntries.md

clean:
	rm -rf $(B) $(O)

.PHONY: all namecheck check docs guide clean
