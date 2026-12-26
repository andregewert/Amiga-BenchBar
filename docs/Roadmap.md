# BenchBar – Plan für die nächsten Funktionen

Stand: 26.12.2026.

Der Plan hält Ziele, Vorschläge und offene Fragen fest, keine fertigen Entwürfe. Vorschläge sind
erst entschieden, wenn der Punkt begonnen wird. Umgesetzte Punkte werden hier gelöscht, ihr
Wissen steht dann im Code.

## Reihenfolge

| Schritt | Punkt | Aufwand |
|---|---|---|
| 1 | Themes: Hintergrundmuster | mittel |
| 2 | Transparenz, zuerst für Menüs | mittel |

## Hintergrundmuster (Schritt 1)

Neuer Schlüssel der Theme-Datei (`src/theme.h`), für `Bar` und `Menu` getrennt: ein Bild, das
gekachelt wird, gelesen über Datatypes.

Auf Bildschirmen mit bis zu 256 Farben sind Icons bisher mit einer festen Farbe hinterlegt, das geht
auf einem Muster nicht.

## Transparenz (Schritt 2)

Nur auf TrueColor-Bildschirmen und nicht dynamisch: Beim Öffnen wird der Inhalt des Bildschirms
aufgenommen und verrechnet. Zuerst für Menüs, die nur kurz offen sind. Die Leiste zeigte ein
veraltetes Bild, sobald sich dahinter etwas ändert; neu aufnehmen ginge nur, wenn sie sich kurz
versteckt.

## Zurückgestellt

- **Weitere Programme für den Infobereich:** z. B. Lautstärke oder freier Speicher. Vorbild ist
  `tray/netstatus/`.
- **Fensterknöpfe gruppieren:** Bei Platzmangel teilen sich mehrere Fenster eines Programms einen
  Knopf. Bisher fallen Fenster ohne Platz ganz weg.
- **Autostart verwalten:** Schalter im AppDbEditor, der ein Programm in `SYS:WBStartup` einträgt.
- **Fenster anordnen:** „Überlappend“ und „Nebeneinander“ im Kontextmenü der Leiste.
