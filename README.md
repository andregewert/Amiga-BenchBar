# BenchBar

*[Deutsche Fassung](README.de.md)*

BenchBar is a taskbar with a start menu for the Workbench of AmigaOS 3.2.

![BenchBar with the theme Classic95](docs/preview.png)

- One button per window; windows can be hidden, grouped and switched with a key
- Start menu with search, quick launch, clock with calendar
- Applets beside the clock: network, CPU and memory, clipboard history, notes, screenshots, two more clocks
- The entries of the start menu are desktop files after the [Desktop Entry Specification](https://specifications.freedesktop.org/desktop-entry/latest/) of freedesktop.org, as on Linux, with [a few differences](https://github.com/andregewert/Amiga-AppDb/blob/main/docs/DesktopEntries.md) for the Amiga
- They are read by **AppDb**, a commodity of its own that other programs can use, too; editor and Shell commands included
- Interfaces for your own programs, applets and ARexx scripts
- Highly configurable, and so meant for small Amigas as well as for high-end systems (PiStorm): what costs time or memory can be switched off
- No patches of the system; native and RTG screens, from 4 colours on; English and German

Fourteen themes come along, your own ones are simple text files. Six of them ([the others](docs/themes-more.png)):

![Six of the themes](docs/themes.png)

*The pictures are previews.*

## Requirements and installation

- AmigaOS 3.2
- recommended: `screennotify.library` by Stefan Becker (Aminet, *ScreenNotify*)

Start the script `Install` in the archive.

## Documentation

The manual is `BenchBar.guide` in the archive, English and German. It can also be read here: [English](docs/guide/BenchBar.en.md), [German](docs/guide/BenchBar.de.md).

For programmers: [BenchBar for developers](docs/guide/Developer.md) explains desktop files, AppDb and applets with examples. Together with a reference, the headers and the client modules it is in the drawer `Developer` of the archive.

## Building

Needs bebbo's amiga-gcc and the NDK 3.2 in `/opt/amiga`, and Python 3; Doxygen and `lha` for the archive.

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
