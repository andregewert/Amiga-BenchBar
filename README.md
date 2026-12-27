# BenchBar

A taskbar for the Workbench of AmigaOS 3.2, modelled on Windows 95/98. Work in progress.

- Bar at the lower edge of the Workbench screen, stays in front
- One button per window, in a stable order; the active window is highlighted
- A click on a button brings the window to the front and activates it
- A click on the button of the active, uncovered window hides it ("minimise"), another click
  shows it again
- Right click on a button: menu to show or hide the window, send it to the back, switch its size or
  close it
- Right click on the start button, the clock or the free area of the bar: menu for hiding all windows and getting them back, with
  AppDbEditor, settings and quit
- Windows of the same program can share a button that shows their number, always or only when space is
  short; a click opens the list of the windows, right click shows, hides or closes all of them
- Key for switching from window to window (default Ctrl-Tab, backwards with Shift). While Ctrl is held
  down, all windows are shown with large icons; releasing it or a click switches, Esc cancels (can be
  switched off)
- Start menu with the installed applications, sorted by category; operated with the mouse or the
  cursor keys, Return and Esc
- Search in the start menu: just start typing; it finds applications of all categories, Return starts
  the first one; Shift with cursor left or right deletes the text on that side of the cursor
- Right click on a program in the start menu: start it, edit it, add it to the quick launch area
- Drop icons of the Workbench on a quick launch icon: the program starts with these files, if it accepts
  any; dropped on a window button they bring the window to the front
  (or open the list of windows)
- Also in the start menu: run a command (window of the Workbench), settings, restart
- Recently used programs at the top of the start menu (can be switched off)
- Quick launch: icons beside the start button for programs you often use, or merged with the windows, so
  that a program and its windows share a place; chosen in AppDbEditor;
  right click on an icon for moving, editing and removing it
- Clock, with the date if wanted, in the format of the Locale preferences; a click on it opens a
  calendar (arrows or cursor keys change the month, a click on the month goes back to today)
- Symbols of other programs beside the clock, with hint and context menu; Shift and right click
  removes one. For programmers and scripts: see "For developers"
- Programs can report that a window needs attention, its button is highlighted then
- Hides itself automatically if wanted
- Font of your choice, or that of the screen
- Themes for the look, six come along; your own ones are simple text files
- Hints: full title of the window or the long date when the mouse rests
- Icons in the start menu, on the start button and on the window buttons, there also for programs that
  are not in the start menu (can be switched off) and for drawers
- **AppDb**: independent commodity that knows the installed applications, usable by other programs,
  too (see below)
- **AppDbEditor**: window for adding, editing and deleting the entries of the start menu, as a tree of categories
- **AppRun**: Shell command that lists and starts programs, adds and deletes their entries
- **AppScan**: Shell command that searches drawers for known programs and enters them into the start menu
- **Applets**: small programs with a symbol beside the clock; you choose which ones are started and in
  which order they appear. **NetStatus** shows whether there is a network connection,
  **SysMeter** the load of the CPU and the memory; **PolarClock** and **BinaryClock** are clocks,
  **ClipHistory** keeps the texts that were copied last, **Notes** is a sheet for notes, **Screenshot** takes pictures of the screen

## Requirements

- AmigaOS 3.2 (intuition.library V47)
- recommended: `screennotify.library` 1.0 by Stefan Becker (Aminet, *ScreenNotify*) in `LIBS:`. With
  it the bar closes together with the Workbench screen and opens again afterwards. Without it the
  running bar keeps the screen open.

## Installation

The script `Install` in the archive knows two kinds of installation and shows what goes where before it copies:

| Part | spread over the system | everything in one drawer |
|---|---|---|
| BenchBar | `SYS:WBStartup` or a drawer of your choice | drawer `BenchBar` |
| BenchBarPrefs | `SYS:Prefs` | the same |
| AppDbEditor | `SYS:Tools` | the same |
| AppDb, if wanted AppRun and AppScan | `C:` | the same |
| `KnownPrograms` (list for AppDbEditor and AppScan) | `S:` | the same |
| Applets | `SYS:Tools/Applets` | `BenchBar/Applets` |
| Themes | `ENVARC:BenchBar/Themes` | `BenchBar/Themes` |
| Catalogs | `LOCALE:Catalogs` | `BenchBar/Catalogs` |
| Entries of the start menu | `SYS:S/Applications` | `SYS:S/Applications` |

With one drawer, only an icon goes to `SYS:WBStartup` for the automatic start; the settings are always in
`ENVARC:BenchBar`. Existing entries and themes are kept.
At the end the installer offers to search drawers for known programs and to enter them into the start menu.

## Usage

```
Run >NIL: BenchBar [INTERVAL <ms>]
```

| Option | Meaning |
|---|---|
| `INTERVAL` | time in milliseconds between two looks for changed windows (50–5000, default 250); higher values take load off slow machines |

To quit, use the menu of the bar, start BenchBar a second time, or use Exchange or `Break` (Ctrl-C). Hidden windows are shown again.

## Settings

**BenchBarPrefs** changes the settings in a window. It opens from the menu of the bar
(right click on the start button), if it is in the same drawer or in `SYS:Prefs`. With `BenchBarPrefs.desktop` from
`Applications` it is also in the start menu (only in `SYS:Prefs`). The tab "About" shows version and license.

The settings are in the text file `ENV:BenchBar/BenchBar.prefs`, permanently in
`ENVARC:BenchBar/BenchBar.prefs`. Changes in `ENV:` take effect at once.

```
AlwaysOnTop=yes
Interval=250
```

| Key | Meaning | Default |
|---|---|---|
| `AlwaysOnTop` | `yes`: the bar stays in front of all windows. `no`: windows may cover it; it comes to the front when the mouse touches the edge of the screen below it | `yes` |
| `AutoHide` | hide the bar while it is not used; it comes back when the mouse touches the edge of the screen below it | `no` |
| `Interval` | like the argument `INTERVAL`, which has priority | `250` |
| `BarWidth` | width of the bar in percent of the screen (20–100; start button and clock always have room) or `auto`: as wide as its content | `theme` (`100`) |
| `BarPosition` | position of a narrower bar: `left`, `center` or `right`; only counts with a `BarWidth` of your own | `theme` (`left`) |
| `ButtonContent` | what start button and window buttons show: `both` (icon and text), `icons` or `text` | `theme` (`both`) |
| `MenuIcons` | icons in the start menu | `theme` (`yes`) |
| `ButtonWidth` | largest width of a window button in characters (4–80) | `theme` (`20`) |
| `GroupWindows` | windows of the same program share a button: `never`, `full` (when they do not fit any more) or `always` | `theme` (`never`) |
| `Font` | font with height, e.g. `helvetica.font/13`; empty: the font of the screen | `theme` (empty) |
| `Theme` | look: name of a file in the drawer `Themes` beside BenchBar or in `ENVARC:BenchBar/Themes`, or its path, see [Themes](#themes); empty: the colours of the screen | empty |
| `Clock` | clock at the right end of the bar | `yes` |
| `ClockDate` | date in the clock | `no` |
| `MenuKey` | key that opens and closes the start menu, written as for commodities (e.g. `lcommand space`); empty: none | `ctrl esc` |
| `WindowKey` | key that activates the next visible window, with Shift the previous one; written as `MenuKey` | `ctrl tab` |
| `Switcher` | while the qualifier of `WindowKey` is held down, all windows are shown with large icons, hidden ones too | `yes` |
| `Hints` | hints when the mouse rests on a window button or the clock | `yes` |
| `QuickLaunch` | quick launch: `yes` (beside the start button), `merged` (among the windows: a click starts the program, then its window takes that place) or `no` | `theme` (`yes`) |
| `Symbols` | symbols of other programs beside the clock; without them the bar starts no applets, either | `yes` |
| `Applets` | applets that start with the bar, in the order of their symbols, separated by commas; a `-` before the name: do not start it, but keep its place | empty |
| `ProgramIcons` | window buttons of programs that are not in the start menu show the icon of the program file | `yes` |
| `Attention` | highlight windows whose program reports that they need attention | `yes` |
| `RecentApps` | recently used programs at the top of the start menu; `no` also deletes the stored list | `yes` |
| `RecentCount` | how many of them (1–10) | `5` |

## Themes

A theme is a text file with the colours, frames, text styles (bold, italic, shadow, outline) and spaces of
the bar, the start menu, the context menus, the calendar and the hints, and with the size of the icons and symbols
(16, 24 or 32), the number on buttons of several windows, a mark (dot or line) for running
programs when quick launch is merged, and background patterns for the bar, the start menu and its search field.
Buttons and menus can be translucent (menus only with more than 256 colours). Choose it in BenchBarPrefs.
A theme can also suggest width and position of the bar, contents, width and grouping of the buttons, the quick launch
area, icons in the start menu and the font. That counts wherever BenchBarPrefs says "Like the theme" (`theme`
in the file, the default); the table has the value for themes that suggest nothing in brackets.
`Classic95`, `Midnight`, `Lagoon`, `Weave`, `Glass` and `Dock` (large icons in the middle of the screen, as wide as needed) come along.

For a theme of your own copy `Example.theme` in the drawer of the themes: it describes all keys. A single
line is enough, everything else stays as it is without a theme:

```
[Bar]
Background=#8090A0
```

Every change of the file is visible as soon as it is saved.

## Start menu and AppDb

The applications are `.desktop` files in `SYS:S/Applications`, modelled on the
[freedesktop.org standard](https://specifications.freedesktop.org/desktop-entry/latest/). Those
for the preferences and the programs in `System`, `Tools` and `Utilities` of AmigaOS 3.2 are in the drawer
`Applications` of the archive, just copy them there (the installer does that). Commodities and programs
without a window of their own are left out. What is not installed does not appear in the menu.

The easiest way is **AppDbEditor**: drag the icon of the program from the Workbench onto the window (or
use "Add..."), enter its name and category, done. Project icons work, too. In the dialog an icon that
is dropped on the row "Icon" becomes the picture of the entry. Changes appear in the start menu at once. Comments, translations and other keys of a file are kept.
A file may name several categories; the start menu and the editor use the first main category.
`AppDbEditor <path>` edits another drawer.

**Find programs...** in AppDbEditor searches a drawer or disk and all drawers in it for known programs that have no entry
yet. Those that are checked are entered. The known programs are in the list of AppScan (see below).

The files can also be written by hand:

```
[Desktop Entry]
Type=Application
Name=Clock
Name[deutsch]=Uhr
Exec=SYS:Utilities/Clock
Categories=Utility;
```

| Key | Meaning |
|---|---|
| `Name`, `GenericName`, `Comment` | texts, translatable with the language name of Locale |
| `Exec` | program with arguments; arguments with spaces in `"` |
| `Icon` | `.info` file or picture (datatypes); without a volume relative to the drawer of the `.desktop` files. Default: the icon of the program |
| `Path` | current directory (Shell start), else the drawer of the program |
| `TryExec` | only show the entry if this file exists |
| `Categories` | submenu: `Utility`, `Development`, `Education`, `Game`, `Graphics`, `Network`, `Office`, `Science`, `AudioVideo`, `System`, `Settings` |
| `Terminal` | `true`: start in a console window |
| `NoDisplay`, `Hidden` | `true`: not shown in the menu, or ignored completely |
| `StartupWMClass` | name of the program that owns the windows, if it differs from `Exec` (for the icon on the window button) |
| `X-Amiga-WindowTitle` | AmigaDOS pattern for the window titles, if the name does not help |
| `X-Amiga-Launch` | `Workbench`: like a double click (tool types, stack of the icon, no arguments), `Shell`: as a command. Default: Workbench if the program has an icon and `Exec` no arguments |
| `X-Amiga-QuickLaunch` | `true`: icon in the quick launch area beside the start button |
| `X-Amiga-QuickLaunchPosition` | place in the quick launch area (from 1 on); without it at the end, by name |

The files are ISO-8859-1, not UTF-8. BenchBar starts AppDb itself if it is in the same drawer or
in `C:`. Exchange can end it.

| Command | Effect |
|---|---|
| `Run >NIL: AppDb [DRAWER <path>]` | start, with another drawer if wanted |
| `AppDb RESCAN` | read the files again, if the file system does not report changes |
| `AppDb CHECK` | list wrong files |
| `AppDb QUIT` | quit |

**AppRun** starts programs from the Shell and from scripts and adds them to the start menu, for example
at the end of an installation:

| Command | Effect |
|---|---|
| `AppRun <name>` | starts a program; `<name>` is the name of the file without `.desktop` or the displayed name, with spaces in `"` |
| `AppRun LIST` | lists all programs, one per line: name of the file and displayed name |
| `AppRun LIST CATEGORY Graphics` | only one category, named as in the files |
| `AppRun LIST FULL` | with program file, categories and comment |
| `AppRun REGISTER <path>` | adds a program or a project with an icon to the start menu, if it has no entry yet; its name is that of the file, its category "Other" |
| `AppRun REGISTER <path> NAME <name> CATEGORY Office` | the same with a name and a category; possible are `Utility`, `Development`, `Education`, `Game`, `Graphics`, `Network`, `Office`, `Science`, `AudioVideo`, `System`, `Settings` and `Other`, also the names in the English start menu like `Internet` |
| `AppRun REGISTER <path> REPLACE` | makes an entry that exists anew, everything else in its file is lost |
| `AppRun UNREGISTER <name>` | deletes an entry, the program itself stays; `<name>` as above or the path of the program. If several entries fit, they are only listed |
| `AppRun RESCAN` | read the files again |

AppDb is started if necessary, but not with `NOSTART`. Return codes: 0 for success, 5 if there is no
such program or entry or `REGISTER` finds one, 10 for other errors.

**AppScan** searches drawers and all drawers in them for known programs with an icon and enters them:

| Command | Effect |
|---|---|
| `AppScan <drawer> [<drawer> ...]` | enters the programs that have no entry yet; of several copies only the topmost one |
| `AppScan <drawer> LIST` | only shows what would be entered |
| `AppScan <drawer> UNKNOWN` | prints the programs that are neither known nor entered, as lines for the list |
| `AppScan <drawer> DATABASE <file>[,<file> ...]` | uses only these lists instead of the usual ones, the first one has priority; can be combined with `LIST` and `UNKNOWN` |

The known programs are in the text file `KnownPrograms`, one per line: name of the file (also a pattern),
category and, if wanted, another displayed name. Your own go into `KnownPrograms.user` in the same drawer or in `S:`;
these lines come first and are not replaced by updates:

```
IBrowse;Internet
PPaint;Graphics;Personal Paint
MUI/MUI;Settings
Demos/#?;-
```

With drawers before the name they have to fit, too; `-` stands for programs that are never entered. Return codes:
0 for success, 5 if a drawer could not be read or after Ctrl-C, 10 for other errors.

Scripts reach AppDb through the ARexx port `APPDB` with `LIST [stem]`, `LAUNCH <name>`, `RESCAN` and
`QUIT`. `<name>` is the name of the file without `.desktop`:

```rexx
/* */
ADDRESS APPDB
LIST apps.
DO i = 0 TO apps.COUNT - 1
   SAY apps.i.ID '-' apps.i.NAME
END
LAUNCH 'Clock'
```

Your own programs use AppDb with `appdb/include/appdb.h` and `appdb/client/appdb_client.c`.

## Applets

Applets are in the drawer `Applets` beside BenchBar or in `SYS:Tools/Applets`. On the page "Applets" of
BenchBarPrefs a check mark switches them on; "Move up" and "Move down" change the order, the first one is
at the left. Applets that are switched on start and end with the bar. Symbols of other programs follow
them, sorted by name.

An applet of your own is a program with a symbol (`benchbar.h`, see "For developers") that is called like its file.

All applets that come along also run without BenchBarPrefs, started from the Shell or the Workbench.
Options are tooltypes of the icon or arguments in the Shell, which have priority:

| Option | Meaning | Default |
|---|---|---|
| `CLICK=<command>` | AmigaDOS command for a click on the symbol, with the full path of the program | check now; ClipHistory and Screenshot: open the menu; Notes: open the window |
| `INTERVAL=<seconds>` | only NetStatus and SysMeter: time between two checks | `5` and `2` |

### PolarClock and BinaryClock

Two clocks, the hint shows date and time. To replace the clock of the bar with one of them, switch it off
in BenchBarPrefs.

- **PolarClock** fills two rings clockwise: the outer one shows the minutes, the inner one the hours (twelve
  hours are a full ring).
- **BinaryClock** shows the four digits of HH:MM as columns of dots, which count 1, 2, 4 and 8 from the
  bottom to the top.

Their colours are further options, as `#RRGGBB` or `none` for transparent:

| Option | Meaning | Default |
|---|---|---|
| `HOURCOLOR` | hours | `#FFD040` |
| `MINUTECOLOR` | minutes | `#60D0FF` |
| `OFFCOLOR` | empty parts of the rings, dark dots | `#505060` |
| `GROUNDCOLOR` | background | `#101018` |

### NetStatus

NetStatus shows beside the clock whether there is a network connection. The hint names the interface
and its address, the context menu offers "Check now" and "Quit". "Connected" means that an interface
is active and has an address; whether the Internet can be reached is not checked.

### SysMeter

Three bars show, from left to right, the load of the CPU, the used Chip RAM and the used Fast RAM; without
Fast RAM there are two. From 85 % on the bar of the CPU is red. The hint gives the numbers. The load is
measured by samples, so the applet hardly takes any time itself.

Colours, written like those of the clocks:

| Option | Meaning | Default |
|---|---|---|
| `CPUCOLOR` | CPU | `#60F080` |
| `HIGHCOLOR` | CPU with a high load | `#FF5048` |
| `CHIPCOLOR` | Chip RAM | `#60D0FF` |
| `FASTCOLOR` | Fast RAM | `#FFD040` |
| `OFFCOLOR` | empty part of the bars | `#505060` |
| `GROUNDCOLOR` | frame | `#101018` |

### ClipHistory

ClipHistory keeps the last six texts that were copied to the clipboard. A click on the symbol shows their
beginnings, the newest one at the top; the text you choose goes to the clipboard again and can be pasted.
"Clear history" forgets them all.

The texts are only kept in memory and are gone when the applet ends. Pictures and texts of more than 32 KB
are not kept.

### Notes

A click on the symbol opens a small window for notes, another one closes it. There is exactly one text, which
is saved by itself: when the window is closed and as soon as another window becomes active. The hint of the
symbol shows its beginning. The window keeps its size and position.

The text is the plain text file `ENVARC:BenchBar/Notes`. Empty lines at its end are not saved.

| Option | Meaning | Default |
|---|---|---|
| `BORDERLESS` | `YES`: a window without title and border, always at the symbol; its size is changed at the left and upper edge | `NO` |

### Screenshot

A click on the symbol opens a menu: the whole Workbench screen, at once or in 5 seconds (enough to open a
menu), or an area. For an area the screen stands still, and you drag a frame with the mouse; Esc or the right
mouse button cancels.

The pictures are saved without asking as `Screenshot-001.iff` and so on (IFF ILBM, with 24 bits on screens
with more than 256 colours). The lamp of the camera shows the result: green for saved, red for a failure. The
hint gives the name or the reason. The mouse pointer is not in the picture.

| Option | Meaning | Default |
|---|---|---|
| `DRAWER` | drawer for the pictures; created if it does not exist | `SYS:Screenshots` |

## ARexx

Scripts reach the bar through the ARexx port `BENCHBAR`:

| Command | Effect |
|---|---|
| `SYMBOL SET <name> [IMAGE <file>] [HINT <text>] [COMMAND <command>]` | shows a symbol beside the clock or changes what is given; a click on it carries out the AmigaDOS command |
| `SYMBOL REMOVE <name>` | removes the symbol |
| `ATTENTION <program> [OFF]` | highlights all windows of a program, or ends that; it is named by its desktop file without `.desktop`, its name in the start menu or its program file |

Arguments with spaces go in `"`, files and programs need their full path. A symbol stays after the
end of the script until it is removed or the bar ends. RC is 0, 5 if there is no such symbol or
window, or 10 for other errors.

```rexx
/* */
ADDRESS BENCHBAR
'SYMBOL SET "Backup" IMAGE "SYS:Utilities/Clock.info" HINT "Backup is running"'
ADDRESS COMMAND 'Copy Work: Backup: ALL QUIET'
'SYMBOL REMOVE "Backup"'
'ATTENTION Shell'
```

## For developers

The drawer `Developer` of the archive has everything for programs, applets and scripts of your own:

| File | Contents |
|---|---|
| `BenchBar.guide` | description of all interfaces of BenchBar and AppDb, with the ARexx ports |
| `C/` | headers and the client modules `benchbar_client.c` and `appdb_client.c`, to be compiled along |
| `Examples/` | `SymbolTest` (symbol with a menu, for the Shell) with its source and `Symbol.rexx` |

In the repository these files are in `api/`, `appdb/include/` and `appdb/client/`; `make guide` makes the
guide (needs Doxygen).

## Known behaviour

When the Workbench screen is closed and opened again (e.g. after changing the screen mode), hidden
windows are visible again.

## Building

Needs bebbo's amiga-gcc and the NDK 3.2 in `/opt/amiga`.

```
git submodule update --init
make          # bin/
make check    # host tests
make dist     # dist/BenchBar.lha
```

## Author

**André Gewert**  
Elisenstraße 4  
23554 Lübeck, Germany  
[agewert@ubergeek.de](mailto:agewert@ubergeek.de) · [www.ubergeek.de](https://www.ubergeek.de)

If you like this software and want to say thank you or support me, please send a postcard
to the address above.

Most of the code was written with [Claude Code](https://claude.com/claude-code) (Anthropic).
Concept, decisions and tests on the Amiga: André Gewert.

## License

MIT, see `LICENSE`. Copyright (c) 2026 André Gewert
