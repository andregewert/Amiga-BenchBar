# AppDb

*[Deutsche Fassung](README.de.md)*

AppDb knows which programs are installed on your Amiga and tells every program that asks. For AmigaOS 3.2.

Every dock, start menu and launcher on the Amiga has its own list of programs, and you fill each one by hand. With AppDb there is one list for all of them: a drawer with one small text file per program.

```
[Desktop Entry]
Type=Application
Name=PicoPaint
Comment=Paints and converts pictures
Comment[deutsch]=Malt und wandelt Bilder
Exec=Work:Graphics/PicoPaint/PicoPaint
Categories=Graphics;
```

Save this as `SYS:S/Applications/PicoPaint.desktop`, and the program is in every menu that uses AppDb, in the right category and in the language of the user. Delete the file, and it is gone.

This is no invention of ours: It is the [Desktop Entry Specification](https://specifications.freedesktop.org/desktop-entry/latest/) of freedesktop.org, which Linux desktops have used for many years, with [a few differences](docs/DesktopEntries.md) for the Amiga.

## What is in it

| Program | Purpose |
|---|---|
| **AppDb** | a small commodity: reads the files, notices changes and hands out the finished list |
| **AppDbEditor** | edits the entries in a window; new ones by dropping an icon |
| **AppRun** | Shell command: lists and starts programs, adds and deletes entries |
| **AppScan** | Shell command: searches drawers and disks for known programs and enters them |

Entries for the programs of AmigaOS 3.2 come along. All programs speak English and German.

## For users

```
AppScan Work: LIST
AppScan Work:
AppRun PicoPaint
AppRun REGISTER Work:Tools/MyTool CATEGORY Utility
```

The first line shows which known programs are on `Work:`, the second enters them. The third starts a program, wherever it is installed. The last one adds a program that is not known.

[BenchBar](https://github.com/andregewert/Amiga-BenchBar), a taskbar with a start menu, shows what can be made of it.

## For authors of programs

One file, written by your installer, and your program appears in all menus. If you prefer a single line, AppRun makes the file:

```
AppRun REGISTER "Work:Graphics/PicoPaint/PicoPaint" CATEGORY Graphics
```

[Desktop entries on AmigaOS](docs/DesktopEntries.md) describes the format. The files are also useful without AppDb: They are plain text in a known place, and anybody may read them.

## For authors of launchers, docks and menus

You write the surface, AppDb does the rest: parsing, translating, sorting, watching the drawer, and starting programs like from the Workbench or from the Shell, with files if you like.

```
const AppList *apps = appdb_get(0);

if (apps) {
    ULONG i;

    for (i = 0; i < apps->count; i++)
        Printf("%s: %s\n", (LONG)apps->entry[i]->category, (LONG)apps->entry[i]->name);
    appdb_release(apps);
}
appdb_launch("PicoPaint");
```

- One C file to compile along, `client/appdb_client.c`, and no library to install.
- All programs share one list in memory. It never changes while you use it; a signal tells you when there is a new one.
- Programs compiled today will work with every later AppDb: The interface only grows.

Scripts use the ARexx port:

```
/* all games */
ADDRESS APPDB
LIST apps.
DO i = 0 TO apps.COUNT - 1
   IF apps.i.CATEGORY = 'Game' THEN SAY apps.i.NAME
END
```

The functions are described in `include/appdb.h`, the list in `include/applist.h`, the commands for ARexx in `include/appdb_rexx.h`. `client/example/AppList.c` is a complete example.

## Installation

AmigaOS 3.2 is required. At present AppDb is part of the archive of [BenchBar](https://github.com/andregewert/Amiga-BenchBar), which installs it, too. A package of its own will follow.

## Building

Needs bebbo's amiga-gcc and the NDK 3.2 in `/opt/amiga`, and Python 3; Doxygen for the documentation.

```
git submodule update --init
make          # bin/
make check    # host tests
make guide    # the format as AmigaGuide
make docs     # the sources as HTML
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
