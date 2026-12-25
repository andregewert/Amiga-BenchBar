# Systembar – Hinweise für Claude

Taskleiste nach dem Vorbild von Windows 95/98 für die Workbench von AmigaOS 3.2, cross-kompiliert
mit bebbos amiga-gcc. Kein ReAction, kein GadTools: ein randloses Intuition-Fenster, in das direkt
gezeichnet wird. Überblick in `README.de.md`.

Gemeinsame Regeln aller Amiga-Projekte kommen aus dem Submodule `amiga-devkit`:

@amiga-devkit/docs/Amiga-Regeln.md

Regeln für Dokumentationskommentare (Doxygen, `make docs`):

@amiga-devkit/docs/Dokumentation.md

## Aufbau

| Datei | Inhalt |
|---|---|
| `src/winlist.c/.h` | portabel: Fenster der Leiste in stabiler Reihenfolge, Abgleich mit Schnappschüssen |
| `src/layout.c/.h` | portabel: Geometrie der Knöpfe, Treffertest |
| `src/windows.c/.h` | Schnappschuss der Fenster des Screens, Verstecken/Zeigen/Aktivieren; im Header steht, was über `HideWindow()` und `ShowWindow()` in V47 bekannt ist |
| `src/draw.c/.h` | gesamtes Aussehen: zeichnet in eine Bitmap und kopiert sie ins Fenster |
| `src/wbnotify.c/.h` | Schließen/Öffnen der Workbench über `screennotify.library` (optional); Reihenfolge von Schließen, Öffnen und Antworten im Header, sonst Deadlock |
| `src/main.c` | Start, zweiter Start beendet, `struct Settings`, Fenster, Timer-Abfrage, Mausklicks |
| `test/hosttest.c` | Host-Test (ASan/UBSan) von winlist und layout |

## Regeln

- `winlist.c` und `layout.c` bleiben reines ANSI-C ohne Amiga-Header.
- Fremde Fenster können jederzeit verschwinden: Zeiger auf sie nur unter `LockIBase()` lesen und vor
  jedem Aufruf unter `Forbid()` prüfen (`find_window()`). Unter `LockIBase()` keine
  Intuition- oder Layers-Funktionen aufrufen.
- Keine Intuition-Funktionen patchen (Entscheidung des Benutzers). Nur der Workbench-Screen.
- ScreenNotify liegt unter `~/AmiLib/ScreenNotify10`. Seine Lizenz verbietet, Dateien daraus in andere
  Pakete zu übernehmen: weder Header noch Library ins Repository oder Archiv kopieren.
- Noch offen: Ablage der Einstellungen (Idee: eigener Voreinsteller, Datei in `ENVARC:`), „immer im
  Vordergrund“ als Einstellung. Bis dahin gibt es nur das Shell-Argument `INTERVAL`.
- Aussehen nur in `draw.c`. Die Bitmap hat keinen Layer, also kein Clipping.
- Noch offen: Texte sind fest im Code („Start“, Fehlermeldungen), Kataloge wie in
  Amiga-Solitaire folgen mit dem Startmenü.
