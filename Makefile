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
           -Wno-pointer-sign -Icommon -Iappdb/include -Iapi -I$(DEVKIT)/src
LDFLAGS := $(CPU) -noixemul -Wl,-u,___stkinit

# portable modules (also in the host test) and the Amiga ones
CORE    := winlist groups badge layout startmenu appmatch image settings calendar recent motifs tray applets theme switcher
AMIGA   := main windows draw pattern tint backdrop menu popup context clock calwin switchwin tip system icons prefsfile themefile themepath recentfile commodity wbnotify server rexx drops
OBJS    := $(addprefix $(B)/bar/,$(addsuffix .o,$(CORE) $(AMIGA) natsort locale timeformat datetext appdb_client))

# the same for AppDb
DBCORE  := desktop packlist deskfile
DBAMIGA := main scan launch rexx deskio quick
DBOBJS  := $(addprefix $(B)/appdb/,$(addsuffix .o,$(DBCORE) $(DBAMIGA) natsort locale appdb_client))

# the editor of AppDb's desktop files
EDOBJS  := $(addprefix $(B)/editor/,main.o entries.o editwin.o search.o drops.o ui.o progscan.o known.o deskfile.o deskio.o deskprog.o desktop.o natsort.o locale.o)

# the Shell command
RUNOBJS  := $(addprefix $(B)/shell/,main.o lookup.o deskfile.o deskio.o deskprog.o desktop.o locale.o appdb_client.o)

# the Shell command that looks for known programs
SCOBJS  := $(addprefix $(B)/appscan/,main.o progscan.o known.o deskfile.o deskio.o deskprog.o desktop.o natsort.o locale.o)

# the applets, programs with a symbol beside the clock: state of the network
NTOBJS  := $(addprefix $(B)/netstatus/,main.o applet.o query.o netinfo.o netpics.o locale.o benchbar_client.o)

# two clocks from the same sources, see applets/clocks/main.c
CKOBJS  := $(addprefix $(B)/clocks/,applet.o colour.o faces.o locale.o timeformat.o datetext.o benchbar_client.o)

# load of the CPU and used memory
SMOBJS  := $(addprefix $(B)/sysmeter/,main.o applet.o colour.o cpuload.o meter.o locale.o benchbar_client.o)

# the texts that were copied last
CHOBJS  := $(addprefix $(B)/cliphistory/,main.o applet.o label.o clipdev.o clips.o clippic.o locale.o benchbar_client.o)

# pictures of the screen
SHOBJS  := $(addprefix $(B)/screenshot/,main.o applet.o grab.o area.o ilbm.o shots.o campic.o locale.o benchbar_client.o)

# a sheet for notes, with a window
NOOBJS  := $(addprefix $(B)/notes/,main.o applet.o label.o notewin.o notefile.o notes.o notepic.o locale.o benchbar_client.o)

# the preferences program
PFOBJS  := $(addprefix $(B)/prefs/,main.o about.o save.o finder.o settings.o applets.o prefsfile.o themepath.o natsort.o locale.o)

HEADERS := $(wildcard prefs/*.h src/*.h common/*.h appdb/src/*.h appdb/editor/*.h appdb/shell/*.h appdb/appscan/*.h appdb/include/*.h api/*.h applets/*/*.h) $(DEVKIT)/src/natsort.h \
           src/messages.h appdb/src/messages.h appdb/editor/messages.h appdb/shell/messages.h appdb/appscan/messages.h prefs/messages.h applets/netstatus/messages.h applets/clocks/messages.h applets/sysmeter/messages.h applets/cliphistory/messages.h applets/notes/messages.h applets/screenshot/messages.h

# the public interfaces, described in BenchBar.guide
DEVHEADERS := api/benchbar.h api/benchbar_rexx.h appdb/include/appdb.h appdb/include/applist.h appdb/include/appdb_rexx.h

# translations: catalogs/<language>.ct -> bin/Catalogs/<language>/<program>.catalog
CATALOGS := $(foreach l,$(basename $(notdir $(wildcard catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard appdb/catalogs/*.ct))),$(O)/Catalogs/$(l)/AppDb.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard appdb/editor/catalogs/*.ct))),$(O)/Catalogs/$(l)/AppDbEditor.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard appdb/shell/catalogs/*.ct))),$(O)/Catalogs/$(l)/AppRun.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard appdb/appscan/catalogs/*.ct))),$(O)/Catalogs/$(l)/AppScan.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard applets/netstatus/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar-NetStatus.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard applets/clocks/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar-Clocks.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard applets/sysmeter/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar-SysMeter.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard applets/cliphistory/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar-ClipHistory.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard applets/notes/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar-Notes.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard applets/screenshot/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBar-Screenshot.catalog) \
            $(foreach l,$(basename $(notdir $(wildcard prefs/catalogs/*.ct))),$(O)/Catalogs/$(l)/BenchBarPrefs.catalog)
EXAMPLES := $(wildcard appdb/examples/*.desktop)
THEMES   := $(wildcard themes/*.theme themes/Patterns/*)
# programs whose $VER string has their name
PROGRAMS := $(addprefix $(O)/,BenchBar BenchBarPrefs AppDb AppDbEditor AppRun AppScan $(addprefix Applets/,NetStatus PolarClock BinaryClock SysMeter ClipHistory Notes Screenshot))

all: charcheck namecheck $(O)/BenchBar $(O)/AppDb $(O)/AppRun $(O)/AppScan $(O)/KnownPrograms $(O)/AppDbEditor $(O)/BenchBarPrefs $(O)/Applets/NetStatus $(O)/Applets/PolarClock $(O)/Applets/BinaryClock $(O)/Applets/SysMeter $(O)/Applets/ClipHistory $(O)/Applets/Notes $(O)/Applets/Screenshot $(O)/Applets/SymbolTest $(O)/Applets/HelloApplet $(O)/AppList $(O)/BenchBar.guide $(O)/Symbol.rexx $(O)/CpuTest $(CATALOGS) \
     $(O)/Applications/BenchBarPrefs.desktop $(O)/Applications/AppDbEditor.desktop \
     $(patsubst appdb/examples/%,$(O)/Applications/%,$(EXAMPLES)) \
     $(patsubst themes/%,$(O)/Themes/%,$(THEMES))

# is each program really the one its file is called? (once two programs shared a variable
# with their objects, and AppRun was a copy of Screenshot)
namecheck: $(PROGRAMS)
	@for f in $(PROGRAMS); do \
		grep -aqF "\$$VER: $${f##*/} " $$f || { echo "$$f is another program"; exit 1; }; done

# the built-in strings; messages.h is in git, so building needs no Python as
# long as the .cd is not changed
src/messages.h: catalogs/BenchBar.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

appdb/src/messages.h: appdb/catalogs/AppDb.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

appdb/editor/messages.h: appdb/editor/catalogs/AppDbEditor.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

appdb/shell/messages.h: appdb/shell/catalogs/AppRun.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

appdb/appscan/messages.h: appdb/appscan/catalogs/AppScan.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

applets/netstatus/messages.h: applets/netstatus/catalogs/BenchBar-NetStatus.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

applets/clocks/messages.h: applets/clocks/catalogs/BenchBar-Clocks.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

applets/sysmeter/messages.h: applets/sysmeter/catalogs/BenchBar-SysMeter.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

applets/cliphistory/messages.h: applets/cliphistory/catalogs/BenchBar-ClipHistory.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

applets/notes/messages.h: applets/notes/catalogs/BenchBar-Notes.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

applets/screenshot/messages.h: applets/screenshot/catalogs/BenchBar-Screenshot.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

prefs/messages.h: prefs/catalogs/BenchBarPrefs.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ DEFINE_STRINGS

$(O)/Catalogs/%/BenchBar.catalog: catalogs/%.ct catalogs/BenchBar.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog catalogs/BenchBar.cd $< $@

$(O)/Catalogs/%/AppDb.catalog: appdb/catalogs/%.ct appdb/catalogs/AppDb.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog appdb/catalogs/AppDb.cd $< $@

$(O)/Catalogs/%/AppDbEditor.catalog: appdb/editor/catalogs/%.ct appdb/editor/catalogs/AppDbEditor.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog appdb/editor/catalogs/AppDbEditor.cd $< $@

$(O)/Catalogs/%/AppRun.catalog: appdb/shell/catalogs/%.ct appdb/shell/catalogs/AppRun.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog appdb/shell/catalogs/AppRun.cd $< $@

$(O)/Catalogs/%/AppScan.catalog: appdb/appscan/catalogs/%.ct appdb/appscan/catalogs/AppScan.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog appdb/appscan/catalogs/AppScan.cd $< $@

$(O)/Catalogs/%/BenchBar-NetStatus.catalog: applets/netstatus/catalogs/%.ct applets/netstatus/catalogs/BenchBar-NetStatus.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog applets/netstatus/catalogs/BenchBar-NetStatus.cd $< $@

$(O)/Catalogs/%/BenchBar-Clocks.catalog: applets/clocks/catalogs/%.ct applets/clocks/catalogs/BenchBar-Clocks.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog applets/clocks/catalogs/BenchBar-Clocks.cd $< $@

$(O)/Catalogs/%/BenchBar-SysMeter.catalog: applets/sysmeter/catalogs/%.ct applets/sysmeter/catalogs/BenchBar-SysMeter.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog applets/sysmeter/catalogs/BenchBar-SysMeter.cd $< $@

$(O)/Catalogs/%/BenchBar-ClipHistory.catalog: applets/cliphistory/catalogs/%.ct applets/cliphistory/catalogs/BenchBar-ClipHistory.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog applets/cliphistory/catalogs/BenchBar-ClipHistory.cd $< $@

$(O)/Catalogs/%/BenchBar-Notes.catalog: applets/notes/catalogs/%.ct applets/notes/catalogs/BenchBar-Notes.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog applets/notes/catalogs/BenchBar-Notes.cd $< $@

$(O)/Catalogs/%/BenchBar-Screenshot.catalog: applets/screenshot/catalogs/%.ct applets/screenshot/catalogs/BenchBar-Screenshot.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog applets/screenshot/catalogs/BenchBar-Screenshot.cd $< $@

$(O)/Catalogs/%/BenchBarPrefs.catalog: prefs/catalogs/%.ct prefs/catalogs/BenchBarPrefs.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog prefs/catalogs/BenchBarPrefs.cd $< $@

$(O)/Applications/BenchBarPrefs.desktop: prefs/BenchBarPrefs.desktop
	@mkdir -p $(dir $@)
	cp $< $@

$(O)/Applications/AppDbEditor.desktop: appdb/editor/AppDbEditor.desktop
	@mkdir -p $(dir $@)
	cp $< $@

$(O)/Applications/%: appdb/examples/%
	@mkdir -p $(dir $@)
	cp $< $@

$(O)/Themes/%: themes/%
	@mkdir -p $(dir $@)
	cp $< $@

# common/ and the client are compiled for each program, with its own messages.h
BARCC   = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Isrc -DCATALOG_NAME='"BenchBar.catalog"' -c $< -o $@
DBCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iappdb/src -DCATALOG_NAME='"AppDb.catalog"' -c $< -o $@
# editor/, shell/ and prefs/ before src/: each has its own messages.h
EDCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iappdb/editor -Iappdb/src -DCATALOG_NAME='"AppDbEditor.catalog"' -c $< -o $@
RUNCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iappdb/shell -Iappdb/src -DCATALOG_NAME='"AppRun.catalog"' -c $< -o $@
SCCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iappdb/appscan -Iappdb/src -DCATALOG_NAME='"AppScan.catalog"' -c $< -o $@
NTCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iapplets/netstatus -Iapplets/common -DCATALOG_NAME='"BenchBar-NetStatus.catalog"' -c $< -o $@
CKCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iapplets/clocks -Iapplets/common -DCATALOG_NAME='"BenchBar-Clocks.catalog"'
SMCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iapplets/sysmeter -Iapplets/common -DCATALOG_NAME='"BenchBar-SysMeter.catalog"' -c $< -o $@
CHCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iapplets/cliphistory -Iapplets/common -DCATALOG_NAME='"BenchBar-ClipHistory.catalog"' -c $< -o $@
NOCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iapplets/notes -Iapplets/common -DAPPLET_STACK=32768 -DCATALOG_NAME='"BenchBar-Notes.catalog"' -c $< -o $@
SHCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iapplets/screenshot -Iapplets/common -DCATALOG_NAME='"BenchBar-Screenshot.catalog"' -c $< -o $@
PFCC    = @mkdir -p $(@D); echo "CC $<"; $(CC) $(CFLAGS) -Iprefs -Isrc -DCATALOG_NAME='"BenchBarPrefs.catalog"' -c $< -o $@

$(B)/bar/%.o: src/%.c $(HEADERS)
	$(BARCC)
$(B)/bar/%.o: common/%.c $(HEADERS)
	$(BARCC)
$(B)/bar/%.o: appdb/client/%.c $(HEADERS)
	$(BARCC)
$(B)/bar/%.o: $(DEVKIT)/src/%.c $(HEADERS)
	$(BARCC)
$(B)/appdb/%.o: appdb/src/%.c $(HEADERS)
	$(DBCC)
$(B)/appdb/%.o: common/%.c $(HEADERS)
	$(DBCC)
$(B)/appdb/%.o: appdb/client/%.c $(HEADERS)
	$(DBCC)
$(B)/appdb/%.o: $(DEVKIT)/src/%.c $(HEADERS)
	$(DBCC)

$(B)/editor/%.o: appdb/editor/%.c $(HEADERS)
	$(EDCC)
$(B)/editor/%.o: appdb/src/%.c $(HEADERS)
	$(EDCC)
$(B)/editor/%.o: $(DEVKIT)/src/%.c $(HEADERS)
	$(EDCC)
$(B)/editor/%.o: common/%.c $(HEADERS)
	$(EDCC)

$(B)/appscan/%.o: appdb/appscan/%.c $(HEADERS)
	$(SCCC)
$(B)/appscan/%.o: appdb/src/%.c $(HEADERS)
	$(SCCC)
$(B)/appscan/%.o: common/%.c $(HEADERS)
	$(SCCC)
$(B)/appscan/%.o: $(DEVKIT)/src/%.c $(HEADERS)
	$(SCCC)

$(B)/shell/%.o: appdb/shell/%.c $(HEADERS)
	$(RUNCC)
$(B)/shell/desk%.o: appdb/src/desk%.c $(HEADERS)
	$(RUNCC)
$(B)/shell/%.o: common/%.c $(HEADERS)
	$(RUNCC)
$(B)/shell/%.o: appdb/client/%.c $(HEADERS)
	$(RUNCC)

$(B)/netstatus/%.o: applets/netstatus/%.c $(HEADERS)
	$(NTCC)
$(B)/netstatus/%.o: common/%.c $(HEADERS)
	$(NTCC)
$(B)/netstatus/%.o: api/%.c $(HEADERS)
	$(NTCC)
$(B)/netstatus/%.o: applets/common/%.c $(HEADERS)
	$(NTCC)

$(B)/sysmeter/%.o: applets/sysmeter/%.c $(HEADERS)
	$(SMCC)
$(B)/sysmeter/%.o: applets/common/%.c $(HEADERS)
	$(SMCC)
$(B)/sysmeter/%.o: common/%.c $(HEADERS)
	$(SMCC)
$(B)/sysmeter/%.o: api/%.c $(HEADERS)
	$(SMCC)

$(B)/cliphistory/%.o: applets/cliphistory/%.c $(HEADERS)
	$(CHCC)
$(B)/cliphistory/%.o: applets/common/%.c $(HEADERS)
	$(CHCC)
$(B)/cliphistory/%.o: common/%.c $(HEADERS)
	$(CHCC)
$(B)/cliphistory/%.o: api/%.c $(HEADERS)
	$(CHCC)

$(B)/notes/%.o: applets/notes/%.c $(HEADERS)
	$(NOCC)
$(B)/notes/%.o: applets/common/%.c $(HEADERS)
	$(NOCC)
$(B)/notes/%.o: common/%.c $(HEADERS)
	$(NOCC)
$(B)/notes/%.o: api/%.c $(HEADERS)
	$(NOCC)

$(B)/screenshot/%.o: applets/screenshot/%.c $(HEADERS)
	$(SHCC)
$(B)/screenshot/%.o: applets/common/%.c $(HEADERS)
	$(SHCC)
$(B)/screenshot/%.o: common/%.c $(HEADERS)
	$(SHCC)
$(B)/screenshot/%.o: api/%.c $(HEADERS)
	$(SHCC)

$(B)/clocks/%.o: applets/clocks/%.c $(HEADERS)
	$(CKCC) -c $< -o $@
$(B)/clocks/%.o: applets/common/%.c $(HEADERS)
	$(CKCC) -c $< -o $@
$(B)/clocks/%.o: common/%.c $(HEADERS)
	$(CKCC) -c $< -o $@
$(B)/clocks/%.o: api/%.c $(HEADERS)
	$(CKCC) -c $< -o $@
$(B)/clocks/polar.o: applets/clocks/main.c $(HEADERS)
	$(CKCC) -DCLOCK_NAME='"PolarClock"' -DCLOCK_FACE=face_polar -c $< -o $@
$(B)/clocks/binary.o: applets/clocks/main.c $(HEADERS)
	$(CKCC) -DCLOCK_NAME='"BinaryClock"' -DCLOCK_FACE=face_binary -c $< -o $@

$(B)/prefs/%.o: prefs/%.c $(HEADERS)
	$(PFCC)
$(B)/prefs/%.o: src/%.c $(HEADERS)
	$(PFCC)
$(B)/prefs/%.o: common/%.c $(HEADERS)
	$(PFCC)
$(B)/prefs/%.o: $(DEVKIT)/src/%.c $(HEADERS)
	$(PFCC)

$(O)/BenchBar: $(OBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/BenchBar.debug $(OBJS)
	$(STRIP) -o $@ $(B)/BenchBar.debug

$(O)/AppDb: $(DBOBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/AppDb.debug $(DBOBJS)
	$(STRIP) -o $@ $(B)/AppDb.debug

$(O)/AppDbEditor: $(EDOBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/AppDbEditor.debug $(EDOBJS)
	$(STRIP) -o $@ $(B)/AppDbEditor.debug

$(O)/AppRun: $(RUNOBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/AppRun.debug $(RUNOBJS)
	$(STRIP) -o $@ $(B)/AppRun.debug

$(O)/AppScan: $(SCOBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/AppScan.debug $(SCOBJS)
	$(STRIP) -o $@ $(B)/AppScan.debug

$(O)/KnownPrograms: appdb/appscan/KnownPrograms
	@mkdir -p $(O)
	cp $< $@

$(O)/BenchBarPrefs: $(PFOBJS)
	@mkdir -p $(O)
	$(CC) $(LDFLAGS) -o $(B)/BenchBarPrefs.debug $(PFOBJS)
	$(STRIP) -o $@ $(B)/BenchBarPrefs.debug

$(O)/Applets/NetStatus: $(NTOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/NetStatus.debug $(NTOBJS)
	$(STRIP) -o $@ $(B)/NetStatus.debug

$(O)/Applets/PolarClock: $(B)/clocks/polar.o $(CKOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/PolarClock.debug $(B)/clocks/polar.o $(CKOBJS)
	$(STRIP) -o $@ $(B)/PolarClock.debug

$(O)/Applets/BinaryClock: $(B)/clocks/binary.o $(CKOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/BinaryClock.debug $(B)/clocks/binary.o $(CKOBJS)
	$(STRIP) -o $@ $(B)/BinaryClock.debug

$(O)/Applets/SysMeter: $(SMOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/SysMeter.debug $(SMOBJS)
	$(STRIP) -o $@ $(B)/SysMeter.debug

$(O)/Applets/ClipHistory: $(CHOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/ClipHistory.debug $(CHOBJS)
	$(STRIP) -o $@ $(B)/ClipHistory.debug

$(O)/Applets/Notes: $(NOOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/Notes.debug $(NOOBJS)
	$(STRIP) -o $@ $(B)/Notes.debug

$(O)/Applets/Screenshot: $(SHOBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(B)/Screenshot.debug $(SHOBJS)
	$(STRIP) -o $@ $(B)/Screenshot.debug

# examples for the interface of the bar, not in the archive's program drawers
$(O)/Symbol.rexx: api/example/Symbol.rexx
	@mkdir -p $(O)
	cp $< $@

$(O)/Applets/SymbolTest: api/example/SymbolTest.c api/benchbar_client.c api/benchbar.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(CPU) -noixemul -o $(B)/SymbolTest.debug api/example/SymbolTest.c api/benchbar_client.c
	$(STRIP) -o $@ $(B)/SymbolTest.debug

$(O)/Applets/HelloApplet: api/example/HelloApplet.c api/benchbar_client.c api/benchbar.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -o $(B)/HelloApplet.debug api/example/HelloApplet.c api/benchbar_client.c
	$(STRIP) -o $@ $(B)/HelloApplet.debug

$(O)/AppList: appdb/client/example/AppList.c appdb/client/appdb_client.c appdb/include/appdb.h appdb/include/applist.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -o $(B)/AppList.debug appdb/client/example/AppList.c appdb/client/appdb_client.c
	$(STRIP) -o $@ $(B)/AppList.debug

# manual for users, English and German (tools/mkguide.py checks links and structure)
$(O)/BenchBar.guide: docs/guide/BenchBar.en.md docs/guide/BenchBar.de.md tools/mkguide.py
	@mkdir -p $(@D)
	python3 tools/mkguide.py $@ "0.1 (25.12.2026)" docs/guide/BenchBar.en.md docs/guide/BenchBar.de.md

# test of the CPU load on the Amiga, not in the archive's program drawers
$(O)/CpuTest: applets/sysmeter/test/CpuTest.c applets/sysmeter/cpuload.c applets/sysmeter/cpuload.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Iapplets/sysmeter -o $(B)/CpuTest.debug applets/sysmeter/test/CpuTest.c applets/sysmeter/cpuload.c
	$(STRIP) -o $@ $(B)/CpuTest.debug

# Amiga sources and texts must be ISO-8859-1 (amiga-devkit/make/charcheck.mk)
LATIN1  := $(wildcard src/*.[ch] api/*.[ch] api/example/* appdb/client/example/* applets/*/*.[ch] applets/*/test/*.c applets/*/catalogs/* common/*.[ch] test/*.c catalogs/* appdb/*/*.[ch] \
           appdb/catalogs/* appdb/examples/* themes/*.theme appdb/editor/*.desktop appdb/editor/catalogs/* appdb/shell/catalogs/* appdb/appscan/catalogs/* appdb/appscan/KnownPrograms prefs/*.[ch] prefs/*.desktop prefs/catalogs/* package/* LICENSE Makefile)
include $(DEVKIT)/make/charcheck.mk

# host tests of the portable modules
test/hosttest: test/hosttest.c common/timeformat.c $(DEVKIT)/src/natsort.c $(addprefix src/,$(addsuffix .c,$(CORE))) $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Isrc -Icommon -Iappdb/include -I$(DEVKIT)/src -o $@ test/hosttest.c common/timeformat.c $(DEVKIT)/src/natsort.c \
		$(addprefix src/,$(addsuffix .c,$(CORE)))

test/appdbtest: appdb/test/appdbtest.c appdb/shell/lookup.c $(DEVKIT)/src/natsort.c $(addprefix appdb/src/,$(addsuffix .c,$(DBCORE))) $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iappdb/src -Iappdb/shell -Iappdb/include -I$(DEVKIT)/src -o $@ \
		appdb/test/appdbtest.c appdb/shell/lookup.c $(DEVKIT)/src/natsort.c $(addprefix appdb/src/,$(addsuffix .c,$(DBCORE)))

test/deskfiletest: appdb/test/deskfiletest.c appdb/src/known.c appdb/src/deskfile.c appdb/src/desktop.c $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iappdb/src -Iappdb/include -o $@ \
		appdb/test/deskfiletest.c appdb/src/known.c appdb/src/deskfile.c appdb/src/desktop.c

test/natsorttest: $(DEVKIT)/src/natsort_test.c $(DEVKIT)/src/natsort.c $(DEVKIT)/src/natsort.h
	cc -g -Wall -Wextra -fsanitize=address,undefined -o $@ $(DEVKIT)/src/natsort_test.c $(DEVKIT)/src/natsort.c

test/netstatustest: applets/netstatus/test/netstatustest.c applets/netstatus/netinfo.c applets/netstatus/netpics.c $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iapplets/netstatus -o $@ applets/netstatus/test/netstatustest.c \
		applets/netstatus/netinfo.c applets/netstatus/netpics.c

test/clockstest: applets/clocks/test/clockstest.c applets/clocks/faces.c applets/common/colour.c $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iapplets/clocks -Iapplets/common -o $@ \
		applets/clocks/test/clockstest.c applets/clocks/faces.c applets/common/colour.c

test/metertest: applets/sysmeter/test/metertest.c applets/sysmeter/meter.c applets/sysmeter/meter.h
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iapplets/sysmeter -o $@ applets/sysmeter/test/metertest.c applets/sysmeter/meter.c

test/cliptest: applets/cliphistory/test/cliptest.c applets/cliphistory/clips.c applets/cliphistory/clippic.c applets/common/label.c $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iapplets/cliphistory -Iapplets/common -o $@ applets/cliphistory/test/cliptest.c \
		applets/cliphistory/clips.c applets/cliphistory/clippic.c applets/common/label.c

test/notestest: applets/notes/test/notestest.c applets/notes/notes.c applets/notes/notepic.c $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iapplets/notes -o $@ applets/notes/test/notestest.c \
		applets/notes/notes.c applets/notes/notepic.c

test/shottest: applets/screenshot/test/shottest.c applets/screenshot/ilbm.c applets/screenshot/shots.c applets/screenshot/campic.c $(HEADERS)
	cc -g -Wall -Wextra -fsanitize=address,undefined -Iapplets/screenshot -o $@ applets/screenshot/test/shottest.c \
		applets/screenshot/ilbm.c applets/screenshot/shots.c applets/screenshot/campic.c

check: test/shottest test/notestest test/cliptest test/metertest test/clockstest test/netstatustest test/hosttest test/appdbtest test/deskfiletest test/natsorttest
	./test/natsorttest
	./test/netstatustest
	./test/clockstest
	./test/metertest
	./test/cliptest
	./test/notestest
	./test/shottest
	./test/hosttest
	./test/deskfiletest appdb/appscan/KnownPrograms
	./test/appdbtest $(EXAMPLES) prefs/BenchBarPrefs.desktop appdb/editor/AppDbEditor.desktop

# documentation comments (Doxygen), fails on warnings
include $(DEVKIT)/make/docs.mk
$(eval $(call DOXYGEN_DOCS,docs,BenchBar,0.1,src common test,$(B)/docs))
$(eval $(call DOXYGEN_DOCS,docs-api,BenchBar interface,0.1,api,$(B)/docs-api))
$(eval $(call DOXYGEN_DOCS,docs-appdb,AppDb,0.1,appdb/include appdb/client appdb/src appdb/test,$(B)/docs-appdb))
$(eval $(call DOXYGEN_DOCS,docs-editor,AppDbEditor,0.1,appdb/editor,$(B)/docs-editor))
$(eval $(call DOXYGEN_DOCS,docs-apprun,AppRun,0.1,appdb/shell,$(B)/docs-apprun))
$(eval $(call DOXYGEN_DOCS,docs-appscan,AppScan,0.1,appdb/appscan,$(B)/docs-appscan))
$(eval $(call DOXYGEN_DOCS,docs-netstatus,NetStatus,0.1,applets/netstatus applets/common,$(B)/docs-netstatus))
$(eval $(call DOXYGEN_DOCS,docs-clocks,PolarClock and BinaryClock,0.1,applets/clocks applets/common,$(B)/docs-clocks))
$(eval $(call DOXYGEN_DOCS,docs-sysmeter,SysMeter,0.1,applets/sysmeter applets/common,$(B)/docs-sysmeter))
$(eval $(call DOXYGEN_DOCS,docs-cliphistory,ClipHistory,0.1,applets/cliphistory applets/common,$(B)/docs-cliphistory))
$(eval $(call DOXYGEN_DOCS,docs-notes,Notes,0.1,applets/notes applets/common,$(B)/docs-notes))
$(eval $(call DOXYGEN_DOCS,docs-screenshot,Screenshot,0.1,applets/screenshot applets/common,$(B)/docs-screenshot))
$(eval $(call DOXYGEN_DOCS,docs-prefs,BenchBarPrefs,0.1,prefs src/settings.h src/prefsfile.h src/applets.h src/themepath.h,$(B)/docs-prefs))

# for developers, both for the archive: an introduction with examples, and the
# reference from the comments (its files are together in one drawer there, so the
# paths are left out)
$(eval $(call DOXYGEN_GUIDE,guide-all,BenchBar-API,0.1 (25.12.2026),$(DEVHEADERS),$(B)/BenchBar-API.guide))
guide: guide-all $(B)/BenchBar-Dev.guide $(B)/DesktopEntries.guide
	@sed -i 's|appdb/include/||g; s|api/benchbar|benchbar|g' $(B)/BenchBar-API.guide

$(B)/BenchBar-Dev.guide: docs/guide/Developer.md tools/mkguide.py
	@mkdir -p $(@D)
	python3 tools/mkguide.py $@ "0.1 (25.12.2026)" docs/guide/Developer.md

# the format of the desktop files, independent of AppDb and BenchBar
$(B)/DesktopEntries.guide: appdb/docs/DesktopEntries.md tools/mkguide.py
	@mkdir -p $(@D)
	python3 tools/mkguide.py $@ "0.1 (25.12.2026)" appdb/docs/DesktopEntries.md

# sample icons of every style (icons/<Style>/*.info) and icons/preview.png
icons:
	python3 tools/icons.py

# enlarged preview of the built-in icons (src/motifs.c), needs Pillow
motifs:
	@mkdir -p $(B)
	python3 tools/menuicons.py $(B)/motifs.png

# pictures of the themes that come along
patterns:
	python3 tools/patterns.py themes/Patterns

# pictures for the README (docs/*.png); ADF is the drawer of the same name on the
# CD of AmigaOS 3.2, for the font and the icons of the programs
preview:
	python3 tools/preview.py $(ADF) docs

# Aminet archive dist/BenchBar.lha and dist/BenchBar.readme (tools/mkdist.py)
dist: all guide
	python3 tools/mkdist.py

clean:
	rm -rf $(B) $(O) dist test/hosttest test/appdbtest test/deskfiletest test/natsorttest test/netstatustest test/clockstest test/metertest test/cliptest test/notestest test/shottest

.PHONY: all namecheck clean check icons motifs patterns guide preview dist
