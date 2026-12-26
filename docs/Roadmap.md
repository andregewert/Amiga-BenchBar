# BenchBar – Plan für die nächsten Funktionen

Stand: 26.12.2026.

Der Plan hält Ziele, Vorschläge und offene Fragen fest, keine fertigen Entwürfe. Vorschläge sind
erst entschieden, wenn der Punkt begonnen wird. Umgesetzte Punkte werden hier gelöscht, ihr
Wissen steht dann im Code.

## Reihenfolge

Jeder Schritt ist für sich nutzbar. Vor Schritt 1 gibt es einen Entwurf mit Beispieldatei und
Vorschaubildern.

| Schritt | Punkt | Aufwand |
|---|---|---|
| 1 | Themes: Farben, Rahmen, Textstil, Zeilenhöhe und Innenabstände; Auswahl der Datei | groß |
| 2 | Themes: Hintergrundmuster und Symbolgröße | mittel |
| 3 | Transparenz, zuerst für Menüs | mittel |

## Themes (Schritte 1 und 2)

**Ziel:** Das Aussehen steht in einer eigenen Datei, die sich weitergeben lässt.

Entschieden:

- Eine Textdatei je Theme, in `ENVARC:BenchBar/Themes/`. BenchBarPrefs bietet nur die (optionale)
  Auswahl der Datei; die einzelnen Werte ändert man in der Datei selbst.
- Ohne Theme bleibt das heutige Aussehen mit den Farben des Bildschirms.
- Farben und Rahmen gelten auch für Startmenü, Kontextmenüs und Kalender. Wenige feste Rahmenarten,
  keine frei gestaltbaren Skins.

Einstellbar:

- **Farben:** Flächen, helle und dunkle Kanten, Text, ausgewählter Eintrag, hervorgehobene Knöpfe.
- **Textstil** je Element (Startknopf, Fensterknöpfe, aktiver Fensterknopf, Uhr, Menüeintrag,
  ausgewählter Eintrag): Textfarbe, Stil (Schatten, Outline, kursiv, fett), Farbe des Effekts.
- **Zeilenhöhe und Innenabstände** je Element (Leiste, Knöpfe, Menüzeilen, Rand der Menüs).
- **Hintergrundmuster:** ein Bild, für Leiste und Startmenü getrennt.
- **Symbolgröße:** 16, 24 oder 32, für Leiste und Menü getrennt. Vorschlag: Die eingebauten Motive
  (16×16) werden bei 32 verdoppelt und bei 24 mittig gezeigt; Symbole neben der Uhr bleiben bei 16.

Das Aussehen bleibt allein in `draw.c`. Auf Bildschirmen mit bis zu 256 Farben sind Icons bisher mit
einer festen Farbe hinterlegt, das geht auf einem Muster nicht.

## Transparenz (Schritt 3)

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
