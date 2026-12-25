# BenchBar – Plan für die nächsten Funktionen

Stand: 25.12.2026. Noch nichts davon ist umgesetzt. Zuerst wird der jetzige Funktionsumfang
ausführlich getestet; Fehler daraus haben Vorrang.

Der Plan hält Ziele, Vorschläge und offene Fragen fest, keine fertigen Entwürfe. Vorschläge sind
erst entschieden, wenn der Punkt begonnen wird. Umgesetzte Punkte werden hier gelöscht, ihr
Wissen steht dann im Code.

## Reihenfolge

| Schritt | Punkt | Aufwand | Hängt ab von |
|---|---|---|---|
| 1 | Shell-Befehl für AppDb | klein | – |
| 2 | Icons für Kategorien und feste Einträge | klein bis mittel | – |
| 3 | Schnittstelle der Leiste für andere Programme | mittel | – |
| 4 | Fenster, die Aufmerksamkeit brauchen („Urgent“) | mittel | 3 (nur für Meldungen von Programmen) |
| 5 | Infobereich („System-Tray“) | mittel bis groß | 3 |
| 6 | Darstellung anpassen (Themes) | mittel bis groß | 2, 4, 5: vorher steht nicht fest, was alles darzustellen ist |

## 1. Shell-Befehl für AppDb

**Ziel:** Programme aus der Shell und aus Skripten abfragen und starten.

- Eigenes kleines Programm in `appdb/`, auf Grundlage von `appdb/client/appdb_client.c`. Es hängt
  wie AppDb nicht von BenchBar ab.
- Funktionen: auflisten (auch nach Kategorie gefiltert), ein Programm starten, neu einlesen.
- Argumente über `ReadArgs()`, Ausgabe zeilenweise und damit leicht weiterzuverarbeiten,
  Rückgabecodes `RETURN_OK`, `RETURN_WARN` (kein solches Programm) und `RETURN_ERROR`.

**Offen:** Name des Befehls. Soll er AppDb selbst starten, wenn es nicht läuft?

**Fertig, wenn** ein Skript ein Programm suchen, starten und den Erfolg am Rückgabecode erkennen kann.

## 2. Icons für Kategorien und feste Einträge

**Ziel:** Auch Kategorien, „Ausführen“, „Einstellungen“ und „Neustart“ haben im Startmenü ein Icon.

- **Eigene Motive** in 16×16 (`ICON_SIZE`) als Vorgabe, damit die Icons ohne weitere Pakete da sind.
- **AISSClassic**, wenn es installiert ist: PNG in 24×24 und 16×16 (Vorsatz `list_`), gelesen aus
  `TBImages:`. Namen, die in der Anleitung stehen: `internet`, `prefs`, `System`, `run`, `reset`,
  `paint`, `mediaplayer`, `cal`. Nicht jede Kategorie hat ein passendes Motiv.
- **Lizenz von AISSClassic:** CC BY-NC-ND 2.0. Bilder daraus weder ins Repository noch ins Archiv
  übernehmen und auch keine veränderten Fassungen verteilen.
- Fehlt der Assign `TBImages:`, darf kein Systemdialog erscheinen.

**Offen:** Soll AISSClassic Vorrang vor den eigenen Motiven haben, oder ist das eine Einstellung?

**Fertig, wenn** das Startmenü mit und ohne AISSClassic vollständig bebildert ist und der Schalter
„Icons im Startmenü“ auch diese Icons ausschaltet.

## 3. Schnittstelle der Leiste für andere Programme

**Ziel:** Ein gemeinsamer Weg, auf dem Programme der Leiste etwas mitteilen. Grundlage für 4 und 5.

- Öffentlicher Message-Port mit eigenem Header und Client-Modul, nach dem Muster von
  `appdb/include/appdb.h`. Dazu ein ARexx-Port für einfache Meldungen aus Skripten.
- **Kein fremder Code in der Leiste:** Andere Programme schicken Daten, gezeichnet wird nur in
  `draw.c`.
- Von Anfang an eine Versionsnummer im Protokoll.
- Zu klären, bevor etwas gebaut wird: Wem gehört der Speicher einer Meldung? Was geschieht, wenn
  das andere Programm abstürzt, und was, wenn BenchBar beendet oder neu gestartet wird?

**Fertig, wenn** der Header dokumentiert ist und ein Beispielprogramm sich an- und abmelden kann.

## 4. Fenster, die Aufmerksamkeit brauchen („Urgent“)

**Ziel:** Der Knopf eines Fensters fällt auf, bis der Anwender es aktiviert.

- **Selbst erkannt**, ohne Mitwirkung der Programme und ohne Patches: Ein Programm, das gerade nicht
  aktiv ist, öffnet ein neues Fenster. Vor der Umsetzung prüfen, ob sich zuverlässig feststellen
  lässt, zu welchem Programm es gehört, und ob das im Alltag nicht zu oft anschlägt.
- **Gemeldet** über die Schnittstelle aus 3 oder ARexx.
- Der Zustand endet, sobald das Fenster aktiv wird oder verschwindet.

**Offen:** Darstellung (andere Farbe, langsames Blinken?). Was gilt bei automatisch ausgeblendeter
Leiste: hervorkommen oder nicht? Abschaltbar in BenchBarPrefs?

## 5. Infobereich („System-Tray“)

**Ziel:** Kleine Symbole neben der Uhr, die von eigenständigen Programmen kommen.

- Ein Programm meldet Bild und Hilfetext an, ändert sie und bekommt Mausklicks zurück.
- Erstes Programm als Probe der Schnittstelle: Anzeige des Netzwerkstatus.
- Der Bereich ist so breit wie nötig; ohne Symbole ist er nicht zu sehen.

**Offen:** Welche weiteren Programme wären nützlich (z. B. Lautstärke, freier Speicher)? Wie lässt
sich der Netzwerkstatus bei den verschiedenen TCP/IP-Stacks abfragen? Zeichnet BenchBar das
Kontextmenü eines Symbols oder das Programm selbst?

## 6. Darstellung anpassen (Themes)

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
