# BenchBar

BenchBar is a taskbar with a start menu for the Workbench of AmigaOS 3.2.

This is the manual. It describes the program from the first start to the options of every applet, and at the end how your own programs, applets and scripts work together with BenchBar.

If you have just installed BenchBar, these pages are enough: [The bar](#the-bar), [The start menu](#the-start-menu) and [Adding programs](#adding-programs).

## Overview

BenchBar consists of several programs:

| Program | Purpose |
|---|---|
| BenchBar | the bar itself, with start menu, quick launch, clock and symbols |
| BenchBarPrefs | changes the settings, see [Settings](#settings) |
| AppDb | a commodity that knows the installed programs; other programs can ask it, too |
| AppDbEditor | adds, changes and deletes the entries of the start menu |
| AppRun | Shell command: starts programs, adds and deletes entries |
| AppScan | Shell command: searches drawers for known programs |
| Applets | small programs with a symbol beside the clock, see [Applets](#applets) |

BenchBar works on the Workbench screen only. It does not patch the system, and it draws everything itself, so that [themes](#themes) can change the whole look.

## Installation

Requirements:

- AmigaOS 3.2
- recommended: `screennotify.library` 1.0 by Stefan Becker (Aminet, ScreenNotify) in `LIBS:`. With it the bar closes together with the Workbench screen and opens again afterwards. Without it the running bar keeps the screen open, for example when the screen mode is changed.

Start the script `Install`. It asks a few questions and shows what goes where before anything is copied. At the end it offers to search your drawers for known programs and to enter them into the start menu.

To try BenchBar without installing it, copy the files of the drawer `Applications` to `SYS:S/Applications` and start BenchBar from its drawer.

### Where everything goes

The installer knows two kinds of installation: BenchBar spread over the system, or in a drawer of its own called BenchBar. AppDb, which it needs, goes to the system in both cases.

| Part | In the system | In its own drawer |
|---|---|---|
| BenchBar | `SYS:WBStartup` or your choice | `BenchBar` |
| BenchBarPrefs | `SYS:Prefs` | `BenchBar` |
| AppDbEditor | `SYS:Tools` | `BenchBar`, but `SYS:Tools` if it is there already |
| AppDb, AppRun, AppScan | `C:` | `C:` |
| KnownPrograms | `S:` | `S:` |
| Applets | `SYS:Tools/Applets` | `BenchBar/Applets` |
| Themes | `ENVARC:BenchBar/Themes` | `BenchBar/Themes` |
| Catalogs | `LOCALE:Catalogs` | `BenchBar/Catalogs`, those of AppDb in `LOCALE:Catalogs` |
| This manual | `LOCALE:Help` | `BenchBar` |
| Start menu entries | `SYS:S/Applications` | `SYS:S/Applications` |

With a drawer of its own only an icon goes to `SYS:WBStartup` for the automatic start. AppDb is always in `C:`, because other programs use it, too, and there is a package of its own for it. If a newer version is installed already, it is kept. The settings are always in `ENVARC:BenchBar`. When you install a new version, entries, themes and the icons of applets that exist already are kept.

### Starting and quitting

BenchBar is started from its icon, from `SYS:WBStartup` or from the Shell:

```
Run >NIL: BenchBar [INTERVAL <ms>]
```

`INTERVAL` is the time in milliseconds between two looks for changed windows (50 to 5000). It has priority over the [setting](#page-bar) of the same name.

To quit, choose "Quit BenchBar" in the menu of the bar, start BenchBar a second time, or use Exchange or `Break`. Hidden windows are shown again.

## The bar

From left to right the bar shows the start button, the quick launch icons, one button per window, the symbols of applets and other programs, and the clock.

Resting the mouse on something shows a hint: the full title of a window, the name of a quick launch icon, the long date, or what an applet has to say.

### Window buttons

The active window has a highlighted button. Buttons keep their order as long as their windows are open.

- A click brings the window to the front and activates it.
- A click on the button of the active, uncovered window hides the window ("minimises" it). Another click shows it again.
- Hidden windows have a recessed button.
- A button that changes its colour belongs to a window that needs attention. Programs have to report this themselves, see [For developers](#for-developers).

If windows are [grouped](#page-look), windows of the same program share one button that shows their number. A click on it opens the list of the windows; a mark in the list shows their state.

Icons of the Workbench can be dropped on the bar. On a window button they bring the window to the front. On a quick launch icon they start the program with these files, if it accepts any.

### Menus of the right mouse button

| Click on | Menu |
|---|---|
| a window button | Show or Hide, Send to back, Zoom, Close |
| a button of several windows | Show all, Hide all, Close all |
| a quick launch icon | Start, Edit entry, Move left, Move right, Remove from quick launch |
| a symbol | the menu of the applet; with Shift: removes the symbol |
| the start button, the clock or the free area | Hide all windows or show them again, edit the start menu, settings, quit BenchBar |

### Switching windows

`Ctrl` + `Tab` activates the next window, with `Shift` the previous one. Meanwhile all windows are shown in the middle of the screen with large icons, hidden ones, too, as long as `Ctrl` is held down.

- Each further `Tab` goes one window on. The mouse can choose, too.
- Releasing `Ctrl` or a click switches to the window.
- `Esc` cancels.

Without the check mark at "Window switcher: show popup" on the [page Bar](#page-bar) each press switches to the next visible window at once. The key can be changed there, too.

### Quick launch

Programs you often use can have an icon beside the start button. There are three ways to put them there:

- a right click on the program in the start menu, then "Add to quick launch"
- the check mark "Show in the quick launch area" in AppDbEditor
- the key `X-Amiga-QuickLaunch` in the [desktop file](#keys-of-desktop-files)

With the setting "Merged with windows" a program and its windows share one place in the bar: The first click starts the program, afterwards the window has the place of the icon. Some themes mark running programs with a dot or a line.

### Clock and calendar

The clock follows the format of the Locale preferences, with the date if you like. A click on it opens a calendar. The arrows or the cursor keys change the month, a click on the name of the month goes back to today, `Esc` closes it.

## The start menu

A click on the start button or `Ctrl` + `Esc` opens the start menu. From top to bottom it contains

- the programs you used last (can be switched off),
- the installed programs, sorted by category,
- "Run..." (the window of the Workbench for commands), "Settings..." and "Restart...".

It is used with the mouse or with the cursor keys, `Return` and `Esc`. A right click on a program offers to start it, to edit its entry and to add it to the quick launch area.

### Searching

Just start typing while the menu is open. The search looks through all categories at once: names first, then descriptions and names of program files. The best result is selected, `Return` starts it. The cursor keys choose another one.

`Shift` + cursor left or right deletes the text on that side of the cursor. `Esc` ends the search.

### Adding programs

The easiest way is AppDbEditor. It opens from the menu of the bar ("Edit start menu...") and shows all entries as a tree of categories.

- Drag the icon of a program from the Workbench onto the window, or choose "Add...".
- Enter a name and a category, done. The start menu changes at once.

Icons of projects work as well, the Workbench opens them with their default tool. An icon that is dropped on the row "Icon" of the dialog becomes the picture of the entry.

| Field | Meaning |
|---|---|
| Name | the name in the start menu |
| Command | the program with its arguments; paths with spaces in quotes |
| Icon | another picture than that of the program: an icon or a picture for which there is a datatype |
| Category | the submenu |
| Start | like from its icon or as a command; "Automatic" is right in most cases |
| In a console window | for programs that print something |
| Show in the menu | without the check mark the entry is only for the quick launch and for the icon on window buttons |
| Show in the quick launch area | an icon in the bar |

`AppDbEditor <path>` edits another drawer than `SYS:S/Applications`. The entries are simple text files, see [Desktop files](#desktop-files).

### Finding programs

"Find programs..." in AppDbEditor searches a drawer or a disk with all drawers in it for known programs that have no entry yet. Those with a check mark are entered. The Shell command [AppScan](#appscan) does the same; both use the list [KnownPrograms](#knownprograms).

## Settings

BenchBarPrefs opens with "Settings..." in the menu of the bar and in the start menu. "Use" applies the settings until the next reset, "Save" keeps them. Changes take effect at once.

Where it says "Like the theme", the [theme](#themes) decides. If the theme suggests nothing, or there is none, the default in the tables counts.

The names in the first column are those of the [settings file](#the-settings-file).

### Page Look

| Key | Meaning | Default |
|---|---|---|
| `Theme` | look of bar and menus: none (colours of the screen) or a file | none |
| `Font` | that of the screen or one of your own | that of the screen |
| `BarWidth` | width of the bar in percent of the screen (20 to 100), or automatic: as wide as its content | 100 |
| `BarPosition` | position of a narrower bar: left, centre or right | left |
| `ButtonContent` | what start button and window buttons show: icons and text, only icons or only text | icons and text |
| `ButtonWidth` | largest width of a window button in characters (4 to 80) | 20 |
| `GroupWindows` | windows of the same program share a button: never, when space is short, always | never |
| `QuickLaunch` | off, beside the start button, or merged with windows, see [Quick launch](#quick-launch) | beside the start button |
| `MenuIcons` | icons in the start menu | yes |

### Page Bar

| Key | Meaning | Default |
|---|---|---|
| `AlwaysOnTop` | the bar stays in front of all windows. Without it windows may cover the bar; it comes to the front when the mouse touches the edge of the screen below it | yes |
| `AutoHide` | the bar hides while it is not used and comes back when the mouse touches the edge of the screen | no |
| `Interval` | time in milliseconds between two looks for changed windows (50 to 5000); higher values take load off slow machines | 250 |
| `Clock` | clock at the right end | yes |
| `ClockDate` | date in the clock | no |
| `Hints` | hints when the mouse rests on something | yes |
| `Attention` | highlight windows that need attention | yes |
| `ProgramIcons` | icons on the buttons of programs that are not in the start menu, taken from the program file | yes |
| `WindowKey` | key for the next window, with Shift for the previous one | `ctrl tab` |
| `Switcher` | window switcher: show a popup with all windows while the qualifier (e.g. Ctrl) is held down; else switch at once | yes |

Keys are written as for all commodities, for example `lcommand space`. An empty field means: no key.

### Page Start menu

| Key | Meaning | Default |
|---|---|---|
| `MenuKey` | key that opens and closes the start menu | `ctrl esc` |
| `RecentApps` | recently used programs at the top; when it is switched off, the stored list is deleted, too | yes |
| `RecentCount` | how many of them (1 to 10) | 5 |

### Page Applets

"Allow applets" shows the symbols beside the clock. Without it BenchBar starts no applets, either (key `Symbols`, default: yes).

Below are the applets that were found. A check mark starts an applet together with the bar. "Move up" and "Move down" change the order, the first one is at the left (key `Applets`: the names, separated by commas; a `-` before the name keeps the place without starting the applet).

### The settings file

The settings are in the text file `ENV:BenchBar/BenchBar.prefs`, permanently in `ENVARC:BenchBar/BenchBar.prefs`. BenchBar notices changes in `ENV:` at once. Your comments in it are kept by BenchBarPrefs.

```
; BenchBar.prefs
AlwaysOnTop=yes
Theme=Midnight
BarWidth=theme
ButtonContent=both
GroupWindows=full
```

- Switches are `yes` or `no`.
- `theme` means "Like the theme". It is possible for all keys of the page Look except `Theme`.
- `BarWidth` also knows `auto`; `BarPosition` is `left`, `center` or `right`.
- `ButtonContent` is `both`, `icons` or `text`.
- `GroupWindows` is `never`, `full` (when space is short) or `always`.
- `QuickLaunch` is `yes`, `no` or `merged`.
- `Font` is a name with a height, such as `helvetica.font/13`.
- `Theme` is the name of a file in the drawer of the themes, or its path.

## Themes

A theme is a text file that describes the look of the bar, the menus, the calendar and the hints: colours, frames, text styles, spaces, patterns, translucent areas and the size of the icons. It can also suggest settings that go well with it. Choose it on the [page Look](#page-look).

| Theme | Look |
|---|---|
| `Classic95` | grey with double frames and a dark blue selection |
| `Midnight` | dark and flat, with more room |
| `Lagoon` | blue green with text shadows and an outlined start button |
| `Weave` | a dark woven bar and a menu on paper |
| `Glass` | translucent buttons and menus over water |
| `Dock` | a bright dock with large icons in the middle of the screen |
| `DockDark` | the same dock in dark |
| `Workbench13` | white, blue, black and orange as in Workbench 1.3; plain and fast |
| `Boing` | red and white before the violet grid of the Boing demo |
| `Carbon` | carbon fibre with orange; quick launch among the windows |
| `Walnut` | dark wood with brass and a menu on linen |
| `Starlight` | a night sky with violet |
| `Aluminium` | bright brushed metal with calm blue |
| `Denim` | blue cotton with orange seams |

Translucent menus need a screen with more than 256 colours. With few colours the nearest ones are used.

The themes are in the drawer `Themes` beside BenchBar or in `ENVARC:BenchBar/Themes`.

### Making a theme

Copy `Example.theme` in the drawer of the themes and choose the copy in BenchBarPrefs. The file lists all sections and keys with an explanation, each one switched off by a `#`.

One line is enough, everything else stays as it is without a theme:

```
[Bar]
Background=#8090A0
```

BenchBar shows every change as soon as the file is saved. So keep it open in an editor and look at the bar while you work.

- `[Bar]`, `[StartButton]`, `[WindowButton]`, `[Clock]`, `[Menu]` and so on are the parts of the bar. Most of them take what is missing from `[Bar]` or `[Menu]`.
- If only `Background` is given, light and dark edges are computed.
- `[Settings]` holds the suggestions, with the keys of the [settings file](#the-settings-file).
- `Pattern` is a small picture that fills an area. `Opacity` makes a colour translucent.

These patterns are in the drawer `Patterns` beside the themes. Each of them can be used with any theme, for example `Pattern=Patterns/Marble.iff` in the section `[Bar]` or `[Menu]`:

- dark: `Carbon.iff`, `Denim.iff`, `Stars.iff`, `Walnut.iff`, `Water.iff`, `Weave.iff`
- light: `Aluminium.iff`, `Dots.iff`, `Grid.iff`, `Linen.iff`, `Marble.iff`, `Paper.iff`

`Background` should have a similar colour, it is used for shades and if the picture is missing.

## Applets

Applets are small programs with a symbol beside the clock. They are in the drawer `Applets` beside BenchBar or in `SYS:Tools/Applets`. Which ones start with the bar is chosen on the [page Applets](#page-applets).

They also run without that, started from the Shell or the Workbench. Every applet has "Quit" in the menu of the right mouse button. `Shift` + right click removes the symbol and ends the applet.

A programmer can add more, see [Your own applets](#your-own-applets).

### Options of all applets

Options are tooltypes in the icon of the applet, also when BenchBar starts it. In the Shell they are arguments, which have priority. After a change the applet has to be started again.

To set one, select the icon, open the window with its information from the menu of the Workbench and remove the brackets around the tooltype, or add it.

| Tooltype | Meaning | Default |
|---|---|---|
| `CLICK=<command>` | AmigaDOS command for a click on the symbol, with the full path of the program, for example `CLICK=SYS:Prefs/Time` | see the applet |
| `INTERVAL=<seconds>` | only NetStatus and SysMeter: time between two looks | 5 or 2 |
| `DONOTWAIT` | for the Workbench, if the applet is in `SYS:WBStartup`: do not wait for its end | set |

Colours are written as `#RRGGBB` or `none` for transparent.

### PolarClock and BinaryClock

Two clocks. PolarClock fills two rings clockwise: the outer one shows the minutes, the inner one the hours; twelve hours are a full ring. BinaryClock shows the four digits of HH:MM as columns of dots, which count 1, 2, 4 and 8 from the bottom to the top.

If one of them is to replace the clock of the bar, switch that off on the [page Bar](#page-bar).

- Hint: the date and the time, for example "28-Dec-26, 10:42", in the format of the Locale preferences.
- Click: with `CLICK` your command, else nothing.
- Menu: Quit.
- Further tooltypes: `CLICK`.

| Tooltype | Meaning | Default |
|---|---|---|
| `HOURCOLOR` | hours | `#FFD040` |
| `MINUTECOLOR` | minutes | `#60D0FF` |
| `OFFCOLOR` | empty parts of the rings, dark dots | `#505060` |
| `GROUNDCOLOR` | background | `#101018` |

### NetStatus

Shows whether there is a network connection. "Connected" means that an interface is active and has an address; whether the Internet can be reached is not checked. The applet never starts the TCP/IP stack itself.

- Hint: the state, with each interface and its address: "Connected - eth0: 192.168.1.20". The other states are "Not connected", "TCP/IP is not running" and "TCP/IP is running, state unknown" (the stack does not answer the question).
- Click: looks at once.
- Menu: Check now, Quit.
- Tooltypes: `CLICK` and `INTERVAL` (5 seconds).

### SysMeter

Three bars show, from left to right, the load of the CPU, the used Chip RAM and the used Fast RAM. Without Fast RAM there are two. From 85 percent on the bar of the CPU is red. The load is measured with samples, so the applet hardly takes any time itself.

- Hint: the numbers: "CPU 35 %, Chip 1,200 of 2,048 KB free, Fast 38 of 64 MB free". The thousands separator is that of the Locale preferences.
- Click: looks at once.
- Menu: Quit.
- Further tooltypes: `CLICK` and `INTERVAL` (2 seconds).

| Tooltype | Meaning | Default |
|---|---|---|
| `CPUCOLOR` | CPU | `#60F080` |
| `HIGHCOLOR` | CPU with a high load | `#FF5048` |
| `CHIPCOLOR` | Chip RAM | `#60D0FF` |
| `FASTCOLOR` | Fast RAM | `#FFD040` |
| `OFFCOLOR` | empty part of the bars | `#505060` |
| `GROUNDCOLOR` | frame | `#101018` |

### ClipHistory

Keeps the last six texts that were copied to the clipboard. Choose one of them, and it goes to the clipboard again and can be pasted.

The texts are only kept in memory and are gone when the applet ends. Pictures and texts of more than 32 KB are not kept.

- Hint: "Clipboard:" with the beginning of the newest text, or "No text was copied yet". "The clipboard cannot be opened" means that the applet cannot work.
- Click: opens the menu.
- Menu: the beginnings of the texts, the newest one first, Clear history, Quit.
- Tooltypes: `CLICK`.

### Notes

A sheet for notes. A click opens a small window, another one closes it. There is exactly one text, and it is saved by itself: when the window is closed and as soon as another window becomes active. The window keeps its size and position.

The text is the plain text file `ENVARC:BenchBar/Notes`. Empty lines at its end are not saved.

- Hint: the beginning of the text, or "No notes yet".
- Click: opens or closes the window.
- Menu: Quit. The window has a menu "Edit" with the usual keys.
- Further tooltypes: `CLICK`.

| Tooltype | Meaning | Default |
|---|---|---|
| `BORDERLESS` | `YES`: a window without title and border, always at the symbol; its size is changed at the left and upper edge | `NO` |

### Screenshot

Saves pictures of the Workbench screen as `Screenshot-001.iff` and so on (IFF ILBM, with 24 bits on screens with more than 256 colours). The mouse pointer is not in the picture.

For an area the screen stands still, and you drag a frame with the mouse; `Esc` or the right mouse button cancels. The five seconds are enough to open a menu that shall be in the picture.

- Hint: "Take a screenshot", afterwards "Saved:" with the name of the file or "Not saved:" with the reason. The lamp of the camera shows it, too: yellow while it waits, green for saved, red for a failure.
- Click: opens the menu.
- Menu: Whole screen, Select an area, Whole screen in 5 seconds, Quit.
- Further tooltypes: `CLICK`.

| Tooltype | Meaning | Default |
|---|---|---|
| `DRAWER` | drawer for the pictures; it is created if it does not exist | `SYS:Screenshots` |

## Commands for the Shell

AppRun, AppScan and AppDb work with the entries of the start menu. AppRun and AppScan give return codes: 0 for success, 5 for "nothing done", 10 for an error.

### AppRun

Starts programs by their names and adds or deletes entries. It starts AppDb if necessary, but not with `NOSTART`.

| Command | Effect |
|---|---|
| `AppRun <name>` | starts a program; the name is that of the desktop file without `.desktop` or the displayed one |
| `AppRun LIST` | lists all programs: name of the file and displayed name |
| `AppRun LIST CATEGORY Graphics` | only one category |
| `AppRun LIST FULL` | with program file, categories and comment |
| `AppRun REGISTER <path>` | adds a program, or a project with an icon, to the start menu |
| `AppRun REGISTER <path> NAME <name> CATEGORY <category>` | the same with a name and a [category](#categories) |
| `AppRun REGISTER <path> REPLACE` | makes an existing entry anew; everything else in its file is lost |
| `AppRun UNREGISTER <name>` | deletes an entry, the program itself stays; the name as above or the path of the program |
| `AppRun RESCAN` | reads the desktop files again |

`REGISTER` without `NAME` uses the name of the file, without `CATEGORY` the category "Other". Names and paths with spaces go in quotes.

Return code 5 means: there is no such program or entry, or `REGISTER` has found an entry and left it alone. If several entries fit for `UNREGISTER`, they are only listed (10).

### AppScan

Searches drawers, and all drawers in them, for known programs with an icon and enters those that have no entry yet. Of several copies only the topmost one counts.

| Command | Effect |
|---|---|
| `AppScan <drawer> [<drawer> ...]` | enters the programs |
| `AppScan <drawer> LIST` | only shows what would be entered |
| `AppScan <drawer> UNKNOWN` | prints programs that are neither known nor entered, as lines for the list |
| `AppScan <drawer> DATABASE <file>[,<file> ...]` | uses these lists instead of the usual ones |

Return code 5 means that a drawer could not be read, or Ctrl-C.

### KnownPrograms

The list of known programs is a text file beside the programs or in `S:`, one program per line: name of the file, category and, if wanted, another displayed name.

Your own lines go into `KnownPrograms.user` in the same place. They have priority, and updates do not touch them.

```
; comment
IBrowse;Internet
PPaint;Graphics;Personal Paint
MUI/MUI;Settings
Demos/#?;-
```

The name may be an AmigaDOS pattern. Drawers before it have to fit, too. `-` stands for programs that are never entered.

### AppDb

BenchBar starts AppDb itself if it is in the same drawer or in `C:`. Exchange can end it.

| Command | Effect |
|---|---|
| `Run >NIL: AppDb [DRAWER <path>]` | start, with another drawer if wanted |
| `AppDb RESCAN` | read the files again, if the file system does not report changes |
| `AppDb CHECK` | list faulty desktop files |
| `AppDb QUIT` | quit |

## Desktop files

Every entry of the start menu is a small text file in `SYS:S/Applications` with the ending `.desktop`. The format is that of the freedesktop.org standard, which Linux desktops use, with a few additions for the Amiga.

```
[Desktop Entry]
Type=Application
Name=Clock
Name[deutsch]=Uhr
Exec=SYS:Utilities/Clock
Categories=Utility;
```

The files are ISO-8859-1, not UTF-8. AppDb notices when a file is added, changed or deleted, and the start menu follows at once. `AppDb CHECK` finds mistakes.

Entries for the programs of AmigaOS 3.2 come along. If a program is not installed, its entry does not appear in the menu.

### Keys of desktop files

`Type`, `Name` and `Exec` are necessary, everything else is optional.

| Key | Meaning |
|---|---|
| `Type` | always `Application` |
| `Name`, `GenericName`, `Comment` | name, kind and description of the program; translated with the name of the language as in Locale: `Name[deutsch]` |
| `Exec` | program with arguments; what contains spaces goes in quotes |
| `TryExec` | the entry is only shown if this file exists; without quotes |
| `Icon` | icon or picture for which there is a datatype, else the icon of the program; without a volume relative to the drawer of the desktop files |
| `Categories` | see [Categories](#categories) |
| `Path` | current directory for a start as a command, else the drawer of the program |
| `Terminal` | `true`: start in a console window |
| `NoDisplay` | `true`: not in the menu, but known for windows and quick launch |
| `Hidden` | `true`: ignore the file completely |
| `StartupWMClass` | name of the process that opens the windows, if it is not that of the program; for the icon on the window button |
| `X-Amiga-WindowTitle` | AmigaDOS pattern for the titles of the windows, if the name does not help |
| `X-Amiga-Launch` | `Workbench`: like a double click (tooltypes, stack of the icon, no arguments); `Shell`: as a command. Without it: Workbench, if the program has an icon and `Exec` no arguments |
| `X-Amiga-QuickLaunch` | `true`: in the quick launch area |
| `X-Amiga-QuickLaunchPosition` | place there, from 1 on; without it at the end |

### Categories

A file may name several categories, separated by `;`. The first one of them that is in this table decides about the submenu. Without any the program is in "Other".

| Category | Submenu |
|---|---|
| `Utility` | Accessories |
| `Development` | Development |
| `Education` | Education |
| `Game` | Games |
| `Graphics` | Graphics |
| `Network` | Internet |
| `Office` | Office |
| `Science` | Science |
| `AudioVideo` | Sound & Video |
| `System` | System |
| `Settings` | Preferences |

AppRun and the list KnownPrograms also understand the names in the second column and `Other`.

## ARexx

BenchBar and AppDb have ARexx ports. Arguments with spaces go in quotes, so the strings of ARexx are best put in single ones. `RC` is 0 for success, 5 if the thing does not exist, and 10 for other errors.

### The port BENCHBAR

| Command | Effect |
|---|---|
| `SYMBOL SET <name> [IMAGE <file>] [HINT <text>] [COMMAND <command>]` | shows a symbol beside the clock, or changes what is given; a click on it carries out the AmigaDOS command |
| `SYMBOL REMOVE <name>` | removes the symbol |
| `ATTENTION <program> [OFF]` | highlights all windows of a program, or ends that |

Files and programs need their full path. The program for `ATTENTION` is named by its desktop file without `.desktop`, by its name in the start menu or by its program file. A symbol stays after the end of the script until it is removed or the bar ends.

```
/* a backup with a symbol */
ADDRESS BENCHBAR
'SYMBOL SET "Backup" IMAGE "SYS:Utilities/Clock.info" HINT "Backup"'
ADDRESS COMMAND 'Copy Work: Backup: ALL QUIET'
'SYMBOL REMOVE "Backup"'
'ATTENTION Shell'
```

### The port APPDB

| Command | Effect |
|---|---|
| `LIST` | names of all desktop files without `.desktop` in `RESULT`, one per line |
| `LIST <stem>` | sets `<stem>COUNT` and, from 0 on, `ID`, `NAME`, `COMMENT`, `PROGRAM`, `CATEGORIES` and `CATEGORY` (the [category](#categories) that counts) of each program |
| `LAUNCH <name>` | starts a program; the name is that of the desktop file without `.desktop` |
| `RESCAN` | reads the desktop files again |
| `VERSION` | version of the interface in `RESULT`, 1 at present |
| `QUIT` | ends AppDb |

```
/* all programs of the start menu */
ADDRESS APPDB
LIST apps.
DO i = 0 TO apps.COUNT - 1
   SAY apps.i.ID '-' apps.i.NAME
END
LAUNCH 'Clock'
```

## For developers

BenchBar is meant to be used by other programs. There are three things you can do, from easy to interesting:

- enter your program into the start menu when it is installed,
- use the list of installed programs in your own program, for example in a launcher or a file manager,
- write an applet, or let your program show a symbol or report a window that needs attention.

These pages give an overview. Everything in detail, with complete examples, is in the drawer [Developer](#the-drawer-developer) of the archive.

### Your program in the start menu

The start menu shows what is in `SYS:S/Applications`. A program has two ways to get there.

**Write the desktop file yourself.** That is the best way: you decide about name, translations, description and category, and it also works if BenchBar is installed later. This part of an Installer script does it; `#dest` is the drawer of your program:

```
(if (= (exists "SYS:S/Applications") 0)
    (makedir "SYS:S/Applications"))
(textfile
    (dest "SYS:S/Applications/MyProgram.desktop")
    (append (cat
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=MyProgram\n"
        "Comment=Paints pictures\n"
        "Comment[deutsch]=Malt Bilder\n"
        "Exec=\"" (tackon #dest "MyProgram") "\"\n"
        "TryExec=" (tackon #dest "MyProgram") "\n"
        "Categories=Graphics;\n")))
```

**Let AppRun do it.** One line in a script or at the end of an installation, if AppRun is there:

```
AppRun REGISTER Work:MyProgram/MyProgram CATEGORY Graphics
```

An entry that exists is kept, because the user may have changed it. `AppRun UNREGISTER MyProgram` removes it again. All keys are listed in [Keys of desktop files](#keys-of-desktop-files).

### Using AppDb in your own programs

AppDb gives every program the sorted list of installed applications, with translated names, icons, categories and command lines. It starts them, with files if you like, and tells you when something has changed.

Your program compiles one more file, `appdb_client.c`, and calls a few functions:

```
const AppList *apps = appdb_get(1UL << sigbit);
if (apps) {
    for (i = 0; i < apps->count; i++)
        Printf("%s\n", (LONG)apps->entry[i]->name);
    appdb_launch("Clock");
    appdb_unsubscribe();
    appdb_release(apps);
}
```

AppDb does not need BenchBar. A program that uses it may put AppDb into its own drawer, `appdb_start()` finds it there or in `C:`.

### Your own applets

An applet is a normal program that shows a symbol through BenchBar. It compiles `benchbar_client.c` along:

```
struct TagItem tags[] = { { BAR_Pixels, (ULONG)pixels },
    { BAR_Hint, (ULONG)"Hello" }, { TAG_DONE, 0 } };
struct BarSymbol *symbol = bar_open("MyApplet", tags, NULL);
```

Then it waits for `bar_signal()`, gets clicks and chosen menu items with `bar_event()` and changes picture, hint and menu with `bar_set()`. BenchBar draws the symbol and the menu in the look of the theme.

For BenchBarPrefs to offer it, two things are necessary: The program is in the drawer `Applets`, and its symbol has the name of its file. A complete applet of some 150 lines is `HelloApplet.c` in the drawer Developer. A single line lets any program highlight one of its windows:

```
bar_attention(window, TRUE);
```

Scripts can do most of this through [ARexx](#the-port-benchbar).

### The drawer Developer

It is in the archive and is not installed. Its documentation is in English.

| File | Contents |
|---|---|
| `BenchBar-Dev.guide` | introduction: desktop files and installers, AppDb and applets step by step |
| `DesktopEntries.guide` | the format of the desktop files in detail |
| `BenchBar-API.guide` | reference of all functions, structures and ARexx commands |
| `C/` | headers and the two client modules to be compiled along |
| `Examples/` | HelloApplet (a small applet), SymbolTest (all kinds of events), AppList (uses AppDb), Symbol.rexx |

Everything is under the MIT License and may be used in your own programs, commercial ones, too.

## Known behaviour

- When the Workbench screen is closed and opened again, for example after changing the screen mode, hidden windows are visible again.
- A bar that hides automatically does not come out while an icon is being dragged.
- If the start menu says "AppDb is not running", AppDb is missing in `C:`, or it was ended with Exchange.

## Author and license

André Gewert, Elisenstraße 4, 23554 Lübeck, Germany

agewert@ubergeek.de, https://www.ubergeek.de

If you like this software and want to say thank you or support me, please send a postcard to the address above.

Most of the code was written with Claude Code (Anthropic). Concept, decisions and tests on the Amiga: André Gewert.

BenchBar is released under the MIT License, see the file `LICENSE`. The sources are in the archive and at https://github.com/andregewert/Amiga-BenchBar.
