# BenchBar – Plan für die nächsten Funktionen

Stand: 26.12.2026.

Der Plan hält Ziele, Vorschläge und offene Fragen fest, keine fertigen Entwürfe. Vorschläge sind
erst entschieden, wenn der Punkt begonnen wird. Umgesetzte Punkte werden hier gelöscht, ihr
Wissen steht dann im Code.

## Zurückgestellt

- **Durchscheinende Leiste:** Die Menüs nehmen den Bildschirm beim Öffnen auf (`src/backdrop.h`). Die
  Leiste ist immer offen und zeigte ein veraltetes Bild, sobald sich dahinter etwas ändert; neu
  aufnehmen ginge nur, wenn sie sich kurz versteckt. Das wurde ausprobiert und verworfen: Fenster hinter der
  Leiste machen es unzuverlässig.
- **SysMeter (nächstes Applet):** drei Balken für CPU, Chip- und Fast-RAM. Offen ist die CPU-Messung: kein
  Zählprogramm mit niedrigster Priorität (hält den Prozessor dauernd beschäftigt), sondern über das
  timer.device in unregelmäßigen Abständen nachsehen, ob gerade eine Task rechnet. Zuerst ein
  Testprogramm. Das Gerüst für Applets ist `applets/common/`.
- **Weitere Applets:** z. B. Lautstärke.
- **Theme-Editor:** eigenes Programm mit Farbwahl und Vorschau. Erst sinnvoll, wenn sich die Schlüssel der
  Themes nicht mehr ändern; bis dahin genügt ein Texteditor, die Leiste zeigt jede Änderung sofort.
- **Fensterknöpfe gruppieren:** Bei Platzmangel teilen sich mehrere Fenster eines Programms einen
  Knopf. Bisher fallen Fenster ohne Platz ganz weg.
- **Autostart verwalten:** Schalter im AppDbEditor, der ein Programm in `SYS:WBStartup` einträgt.
- **Fenster anordnen:** „Überlappend“ und „Nebeneinander“ im Kontextmenü der Leiste.
