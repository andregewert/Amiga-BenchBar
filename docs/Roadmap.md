# BenchBar – Plan für die nächsten Funktionen

Stand: 26.12.2026.

Der Plan hält Ziele, Vorschläge und offene Fragen fest, keine fertigen Entwürfe. Vorschläge sind
erst entschieden, wenn der Punkt begonnen wird. Umgesetzte Punkte werden hier gelöscht, ihr
Wissen steht dann im Code.

## Reihenfolge

| Schritt | Punkt | Aufwand |
|---|---|---|
| 1 | Darstellung anpassen (Themes) | mittel bis groß |

## 1. Darstellung anpassen (Themes)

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

- **Weitere Programme für den Infobereich:** z. B. Lautstärke oder freier Speicher. Vorbild ist
  `tray/netstatus/`.
- **Fensterknöpfe gruppieren:** Bei Platzmangel teilen sich mehrere Fenster eines Programms einen
  Knopf. Bisher fallen Fenster ohne Platz ganz weg.
- **Autostart verwalten:** Schalter im AppDbEditor, der ein Programm in `SYS:WBStartup` einträgt.
- **Fenster anordnen:** „Überlappend“ und „Nebeneinander“ im Kontextmenü der Leiste.
