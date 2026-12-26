# BenchBar – Plan für die nächsten Funktionen

Stand: 26.12.2026.

Der Plan hält Ziele, Vorschläge und offene Fragen fest, keine fertigen Entwürfe. Vorschläge sind
erst entschieden, wenn der Punkt begonnen wird. Umgesetzte Punkte werden hier gelöscht, ihr
Wissen steht dann im Code.

## Reihenfolge

| Schritt | Punkt | Aufwand | Hängt ab von |
|---|---|---|---|
| 1 | Schnittstelle der Leiste für andere Programme (Rest) | klein | – |
| 2 | Fenster, die Aufmerksamkeit brauchen („Urgent“) | mittel | 1 (nur für Meldungen von Programmen) |
| 3 | Infobereich („System-Tray“): Netzwerkstatus | mittel | 1 |
| 4 | Darstellung anpassen (Themes) | mittel bis groß | 2, 3: vorher steht nicht fest, was alles darzustellen ist |

## 1. Schnittstelle der Leiste für andere Programme

Symbole neben der Uhr sind umgesetzt (`api/benchbar.h`). Es fehlen die Meldung für ein Fenster
(zusammen mit 2), der ARexx-Port und der Netzwerkstatus. Entwurf dazu: `Schnittstelle.md`.

## 2. Fenster, die Aufmerksamkeit brauchen („Urgent“)

**Ziel:** Der Knopf eines Fensters fällt auf, bis der Anwender es aktiviert.

- **Selbst erkannt**, ohne Mitwirkung der Programme und ohne Patches: Ein Programm, das gerade nicht
  aktiv ist, öffnet ein neues Fenster. Vor der Umsetzung prüfen, ob sich zuverlässig feststellen
  lässt, zu welchem Programm es gehört, und ob das im Alltag nicht zu oft anschlägt.
- **Gemeldet** über die Schnittstelle aus 1 oder ARexx.
- Der Zustand endet, sobald das Fenster aktiv wird oder verschwindet.

**Offen:** Darstellung (andere Farbe, langsames Blinken?). Was gilt bei automatisch ausgeblendeter
Leiste: hervorkommen oder nicht? Abschaltbar in BenchBarPrefs?

## 3. Infobereich („System-Tray“)

Der Bereich selbst ist umgesetzt. Es fehlt `NetStatus` als erstes richtiges Programm, siehe
`Schnittstelle.md`.

**Offen:** Welche weiteren Programme wären nützlich (z. B. Lautstärke, freier Speicher)?

## 4. Darstellung anpassen (Themes)

**Ziel:** Hintergrundmuster, Rahmenart und Rahmenfarben sind einstellbar.

- Klein anfangen: wenige feste Rahmenarten, einige Farben, ein Bild als Hintergrundmuster der
  Leiste. Frei gestaltbare Skins vorerst nicht.
- Das Aussehen bleibt allein in `draw.c`. Die Vorgabe bleibt das heutige Aussehen mit den Farben des
  Bildschirms.
- Text muss auf jedem Muster lesbar bleiben; auf Bildschirmen mit wenigen Farben gibt es eine
  einfache Rückfalldarstellung.

**Offen:** Geht es um „Farben anpassen“ oder um ein „ganz anderes Aussehen“? Eigene Theme-Dateien
oder nur Einstellungen in `BenchBar.prefs`? Gilt ein Theme auch für die Menüs?

## Zurückgestellt

- **Fensterknöpfe gruppieren:** Bei Platzmangel teilen sich mehrere Fenster eines Programms einen
  Knopf. Bisher fallen Fenster ohne Platz ganz weg.
- **Autostart verwalten:** Schalter im AppDbEditor, der ein Programm in `SYS:WBStartup` einträgt.
- **Fenster anordnen:** „Überlappend“ und „Nebeneinander“ im Kontextmenü der Leiste.
