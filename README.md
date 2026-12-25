# Systembar

A taskbar for the Workbench of AmigaOS 3.2, modelled on Windows 95/98. Work in progress.

- Bar at the lower edge of the Workbench screen, stays in front
- One button per window, in a stable order; the active window is highlighted
- A click on a button brings the window to the front and activates it
- A click on the button of the active, uncovered window hides it ("minimise"), another click
  shows it again
- Start button as a placeholder, without a function yet

## Requirements

- AmigaOS 3.2 (intuition.library V47)
- recommended: `screennotify.library` 1.0 by Stefan Becker (Aminet, *ScreenNotify*) in `LIBS:`. With
  it the bar closes together with the Workbench screen and opens again afterwards. Without it the
  running bar keeps the screen open.

## Usage

```
Run >NIL: Systembar [INTERVAL <ms>]
```

| Option | Meaning |
|---|---|
| `INTERVAL` | time in milliseconds between two looks for changed windows (50–5000, default 250); higher values take load off slow machines |

To quit, start Systembar a second time or use `Break` (Ctrl-C). Hidden windows are shown again.

## Known behaviour

When the Workbench screen is closed and opened again (e.g. after changing the screen mode), hidden
windows are visible again.

## Building

Needs bebbo's amiga-gcc and the NDK 3.2 in `/opt/amiga`.

```
git submodule update --init
make          # bin/Systembar
make check    # host test
```

## License

MIT, see `LICENSE`. Copyright (c) 2026 André Gewert
