# Desktop entries on AmigaOS

A desktop entry is a small text file that describes an installed program: its name, what it is for, its icon and how to start it. On Linux every program brings one along, and every start menu, dock and search reads them. This document describes the same for AmigaOS 3.2.

It is for authors of programs, who write such files, and for authors of launchers, docks and file managers, who read them. Nobody needs a certain program for that: The files are plain text in a known place. AppDb is one reader, and it hands what it has read to other programs.

Status: draft 1, December 2026. It is based on version 1.5 of the [Desktop Entry Specification](https://specifications.freedesktop.org/desktop-entry/latest/) of freedesktop.org. What is not mentioned here is as described there.

## In short

```
[Desktop Entry]
Type=Application
Name=PicoPaint
Comment=Paints and converts pictures
Comment[deutsch]=Malt und wandelt Bilder
Exec=Work:Graphics/PicoPaint/PicoPaint
TryExec=Work:Graphics/PicoPaint/PicoPaint
Categories=Graphics;
```

Save this as `SYS:S/Applications/PicoPaint.desktop`, in ISO-8859-1. That is all.

### Differences from freedesktop.org

| Subject | freedesktop.org | AmigaOS |
|---|---|---|
| Encoding | UTF-8 | ISO-8859-1 |
| Place | `applications` in several data directories | the drawer `SYS:S/Applications` |
| Name of the file | reversed domain, `org.example.Paint` | name of the program, `PicoPaint` |
| Languages | codes, `Name[de]` | names of Locale, `Name[deutsch]` |
| `Icon` | name in an icon theme or path | AmigaDOS path; often not needed at all |
| `Exec` | command line for a Unix system | program with AmigaDOS path; see [Exec](#exec) |
| Way of starting | always a command | like from the Workbench or from the Shell |
| `OnlyShowIn`, `NotShowIn` | names of desktops | the name of this one is `Amiga` |
| Additional keys | `X-PRODUCT-...` | four keys `X-Amiga-...` are defined here |

## Files

### Place and name

- The files are in `SYS:S/Applications`. Sub-drawers are not read. The drawer belongs to nobody in particular: Installers may make it if it is missing.
- The name is that of the program with the ending `.desktop`. Upper and lower case do not matter.
- The name without the ending is the **id** of the program. Other programs remember it, so it should never change.
- Names of files have at most 30 characters on many Amigas, so an id should have at most 22.
- Ids should not contain spaces. They are typed in the Shell and in scripts.

### Rules for writers

- An installer writes the file, because only then the place of the program is known.
- An existing file belongs to the user, who may have changed it. An installer keeps it unless the program has got a new place.
- Whoever changes a file keeps everything else in it: comments, unknown keys, translations and other groups.
- To remove a program from the menus, delete its file.
- `NoDisplay=true` and `Hidden=true` are for users who want to get rid of an entry without deleting it.

### Rules for readers

- Ignore unknown keys and groups. They are not errors.
- Leave out files that are not valid, and go on with the others.
- Watch the drawer with `StartNotify()`, so that changes are visible at once. Not every file system reports them, so offer a way to read again.
- Sort by the translated name, not by the id.

## Format

- Lines end with a line feed. A carriage return before it is ignored.
- Empty lines and lines that begin with `#` are comments.
- The keys are in the group `[Desktop Entry]`. Other groups are ignored.
- A line is `Key=Value`. Spaces around the `=` do not count.
- Names of keys, and the values `true` and `false`, are written exactly as here, with upper and lower case.
- A key appears only once. If there are several, the last one counts.
- In values `\s` is a space, `\n` a new line, `\t` a tab, `\r` a carriage return and `\\` a backslash.
- Elements of a list are separated by `;`, and there should be one at the end, too.
- AppDb reads files of up to 32 KB.

### Languages

`Name`, `GenericName`, `Comment` and `Icon` can be translated. The name of the language goes in brackets, as it is called in the Locale preferences: `deutsch`, `français`, `italiano`, `español`. Upper and lower case do not matter. There are no countries.

```
Name=Clock
Name[deutsch]=Uhr
Name[italiano]=Orologio
```

The key without a language always has to be there and should be English. A reader takes the first of the user's preferred languages for which there is a translation, else the key without a language. That is decided for each key on its own.

The languages are those of `struct Locale`, `loc_PrefLanguages`. English in this list ends the search, because the keys without a language are English.

## Keys

`Type`, `Name` and `Exec` are necessary. A good entry also has `Comment`, `TryExec` and `Categories`.

| Key | Meaning |
|---|---|
| `Type` | `Application`; files of another type are ignored |
| `Name` | name of the program |
| `GenericName` | what kind of program it is, for example `Text editor` |
| `Comment` | one short sentence that says what it does |
| `Exec` | how to start it, see [Exec](#exec) |
| `TryExec` | full path of a file; if it does not exist, the entry is ignored |
| `Icon` | see [Icon](#icon) |
| `Categories` | see [Categories](#categories) |
| `MimeType` | list of the types of files it can open, see [Types of files](#types-of-files) |
| `Path` | current directory, see [How a program is started](#how-a-program-is-started) |
| `Terminal` | `true`: it needs a console window |
| `NoDisplay` | `true`: not in menus, but known for everything else, for example for the icon of its windows |
| `Hidden` | `true`: as if the file did not exist |
| `OnlyShowIn`, `NotShowIn` | lists of desktops where it is or is not in the menus; here the desktop is `Amiga` |
| `StartupWMClass` | see [Windows of a program](#windows-of-a-program) |

The other keys of freedesktop.org have no meaning on AmigaOS yet. `Keywords` and `Actions` may be written nevertheless, exactly as described there: They do no harm, and a reader may use them one day.

### Exec

The program with its arguments, separated by spaces.

```
Exec=SYS:Utilities/Clock
Exec="Work:My Tools/Report" MONTH "last year"
Exec=NewShell
```

- The program has a full AmigaDOS path. A name without a path is for commands in the path of the Shell.
- What contains a space goes in double quotes, the program, too. An installer should always quote it.
- Special characters of the Shell need quotes as well: `;` `*` `|` `<` `>` `&` `(` `)` `$` and the backquote.
- Inside quotes a backslash goes before `"`, a backquote, `$` and a backslash. Since a backslash is also a special character of values, each one is written twice in the file: `\\"` for a quote, `\\\\` for a backslash.
- This is the quoting of freedesktop.org. A reader turns it into that of AmigaDOS, for example `*"` for a quote inside an argument.

A percent sign introduces a field code, so a real one is `%%`.

| Code | Meaning |
|---|---|
| `%c` | the translated name |
| `%f`, `%F`, `%u`, `%U` | place for files; removed, files are appended at the end instead |
| `%i`, `%k` and the obsolete `%d`, `%D`, `%n`, `%N`, `%v`, `%m` | removed |

An entry with any other code is not valid.

### Icon

Without this key the program is shown with its own icon, so most entries do not need it.

- The value is the path of an icon file with `.info`, or of a picture for which there is a datatype.
- A path without a volume begins at the drawer of the desktop files.
- Names from icon themes, as on Linux, are not supported.

### Categories

The first category in the list that is in this table is the main category. It decides about the submenu. Others may follow or go before, they give more details, for example `TextEditor` or `Clock`.

| Category | For |
|---|---|
| `Utility` | small tools, viewers, editors for texts |
| `Development` | compilers, editors for programmers, debuggers |
| `Education` | learning programs |
| `Game` | games |
| `Graphics` | paint programs, converters, image viewers |
| `Network` | browsers, mail, FTP, chat |
| `Office` | word processing, spreadsheets, databases |
| `Science` | mathematics, astronomy and the like |
| `AudioVideo` | players, trackers; also `Audio` and `Video` |
| `System` | disks, monitors, shells |
| `Settings` | preferences |

These are the main categories of the [Desktop Menu Specification](https://specifications.freedesktop.org/menu-spec/latest/). A program without one of them belongs in a submenu for all others.

### Types of files

`MimeType` tells which files the program can open, so that a file manager or another tool can offer it for them.

```
MimeType=image/png;image/gif;
```

- The values are MIME types as in the [list of IANA](https://www.iana.org/assignments/media-types/), in lower case. Write each type; there are no patterns like `image/*`.
- Name only types that the program can really open when it is started with such a file.
- AmigaOS itself does not know MIME types. How a reader finds out the type of a file is not defined here yet, nor are the names for types that only exist on the Amiga.

## Keys for AmigaOS

| Key | Meaning |
|---|---|
| `X-Amiga-Launch` | `Workbench` or `Shell`, see [How a program is started](#how-a-program-is-started) |
| `X-Amiga-WindowTitle` | AmigaDOS pattern, see [Windows of a program](#windows-of-a-program) |
| `X-Amiga-QuickLaunch` | `true`: the user wants it in the quick launch area of a dock or taskbar |
| `X-Amiga-QuickLaunchPosition` | its place there, a number from 1 on; without it at the end |

The quick launch keys are a choice of the user. Programs should not come with them.

Names that begin with `X-Amiga-` are reserved for this document. Keys for a single program get its name: `X-PicoPaint-...`.

### How a program is started

Unlike other systems AmigaOS has two ways. **Like from the Workbench** is a double click: The program gets its tooltypes, the stack of its icon and a startup message. **Like from the Shell** it gets a command line.

| Entry | Way |
|---|---|
| `X-Amiga-Launch=Workbench` | Workbench |
| `X-Amiga-Launch=Shell` | Shell |
| `Exec` has arguments | Shell |
| `Terminal=true` | Shell |
| the program has an icon | Workbench |
| all others | Shell |

The first line that applies decides. So for most programs nothing has to be written.

- `Exec` may also name a project, that is a file whose icon has a default tool. It needs `X-Amiga-Launch=Workbench`.
- Started from the Workbench, arguments in `Exec`, `Path` and `Terminal` have no effect.
- Started from the Shell, `Path` is the current directory, without it the drawer of the program.
- Files that the user has dropped on the program are passed like icons selected together with it, or as additional arguments with their full paths.

### Windows of a program

A taskbar or dock wants to know which program a window belongs to, to show its icon. It compares in this order:

- `StartupWMClass` with the name of the process that has opened the window. Only necessary if that is not the name of the program file.
- the name of the program file in `Exec` with this name, if there is no `StartupWMClass`,
- `X-Amiga-WindowTitle`, an AmigaDOS pattern, with the title of the window.

Upper and lower case do not matter for the names.

```
Exec=NewShell
X-Amiga-WindowTitle=AmigaShell#?
```

## Tools

AppDb comes with programs that write, check and read desktop entries. They are not necessary, but they save work.

- `AppDb CHECK` prints what is wrong with the files in the drawer.
- `AppRun REGISTER <path>` makes an entry for a program, `AppRun UNREGISTER` deletes it.
- AppDbEditor is an editor with a window.
- With `appdb.h` other programs get the finished list: sorted, translated, with a message for each change.
