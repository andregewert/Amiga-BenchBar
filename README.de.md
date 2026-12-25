# Systembar

Eine Taskleiste für die Workbench von AmigaOS 3.2, nach dem Vorbild von Windows 95/98.
In Entwicklung.

- Leiste am unteren Rand des Workbench-Bildschirms, bleibt im Vordergrund
- Ein Knopf je Fenster, in fester Reihenfolge; das aktive Fenster ist hervorgehoben
- Klick auf einen Knopf holt das Fenster nach vorn und aktiviert es
- Klick auf den Knopf des aktiven, unverdeckten Fensters versteckt es („minimieren“), ein weiterer
  Klick zeigt es wieder
- Start-Knopf als Platzhalter, noch ohne Funktion

## Voraussetzungen

- AmigaOS 3.2 (intuition.library V47)
- empfohlen: `screennotify.library` 1.0 von Stefan Becker (Aminet, *ScreenNotify*) in `LIBS:`. Damit
  schließt sich die Leiste mit dem Workbench-Bildschirm und öffnet sich danach wieder. Ohne die
  Library hält die laufende Leiste den Bildschirm offen.

## Benutzung

```
Run >NIL: Systembar [INTERVAL <ms>]
```

| Option | Bedeutung |
|---|---|
| `INTERVAL` | Abstand in Millisekunden, in dem die Leiste nach geänderten Fenstern sieht (50–5000, Vorgabe 250); größere Werte entlasten langsame Rechner |

Beenden: Systembar ein zweites Mal starten oder `Break` (Ctrl-C). Versteckte Fenster werden dabei
wieder angezeigt.

## Bekanntes Verhalten

Wird der Workbench-Bildschirm geschlossen und neu geöffnet (z. B. beim Wechsel des
Bildschirmmodus), sind versteckte Fenster danach wieder sichtbar.

## Bauen

Braucht bebbos amiga-gcc und das NDK 3.2 unter `/opt/amiga`.

```
git submodule update --init
make          # bin/Systembar
make check    # Host-Test
```

## Lizenz

MIT, siehe `LICENSE`. Copyright (c) 2026 André Gewert
