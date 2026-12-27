# BenchBar

Eine Taskleiste für die Workbench von AmigaOS 3.2, nach dem Vorbild von Windows 95/98.
In Entwicklung.

- Leiste am unteren Rand des Workbench-Bildschirms, bleibt im Vordergrund
- Ein Knopf je Fenster, in fester Reihenfolge; das aktive Fenster ist hervorgehoben
- Klick auf einen Knopf holt das Fenster nach vorn und aktiviert es
- Klick auf den Knopf des aktiven, unverdeckten Fensters versteckt es („minimieren“), ein weiterer
  Klick zeigt es wieder
- Rechtsklick auf einen Knopf: Menü zum Zeigen oder Verstecken, Nach-hinten-Legen, Umschalten der
  Größe und Schließen des Fensters
- Rechtsklick auf den Startknopf, die Uhr oder die freie Fläche der Leiste: Menü zum Verstecken und Zurückholen aller Fenster, mit
  AppDbEditor, Einstellungen und Beenden
- Fenster desselben Programms können sich einen Knopf mit ihrer Anzahl teilen, immer oder nur bei
  Platzmangel; ein Klick öffnet die Liste der Fenster, ein Rechtsklick zeigt, versteckt oder schließt alle
- Taste zum Durchschalten der Fenster (Vorgabe Ctrl-Tab, mit Shift rückwärts). Solange Ctrl gehalten
  wird, erscheinen alle Fenster mit großen Icons; Loslassen oder ein Klick wechselt, Esc bricht ab
  (abschaltbar)
- Startmenü mit den installierten Programmen, nach Kategorien geordnet; Bedienung mit Maus oder
  Cursortasten, Return und Esc
- Suche im Startmenü: einfach lostippen; gefunden werden Programme aller Kategorien, Return startet den
  ersten Treffer; Shift mit Cursor links oder rechts löscht den Text auf dieser Seite des Cursors
- Rechtsklick auf ein Programm im Startmenü: starten, bearbeiten, zum Schnellstart hinzufügen
- Im Startmenü außerdem: Befehl ausführen (Dialog der Workbench), Einstellungen, Neustart
- Zuletzt benutzte Programme oben im Startmenü (abschaltbar)
- Icons der Workbench auf den Schnellstart ziehen: Das Programm startet mit diesen Dateien, sofern es
  Dateien annimmt; auf einen Fensterknopf gezogen, kommt das Fenster nach vorn (oder die
  Liste der Fenster öffnet sich)
- Schnellstart: Icons neben dem Startknopf für häufig benutzte Programme, ausgewählt im AppDbEditor;
  Rechtsklick auf ein Icon zum Verschieben, Bearbeiten und Entfernen. Auf Wunsch zusammengefasst mit den
  Fenstern: Programm und Fenster teilen sich einen Platz
- Uhr, auf Wunsch mit Datum, im Format der Locale-Voreinstellungen; ein Klick darauf öffnet einen
  Kalender (Pfeile oder Cursortasten blättern, ein Klick auf den Monat führt zurück zu heute)
- Symbole anderer Programme neben der Uhr, mit Hilfetext und Kontextmenü; Shift und Rechtsklick
  entfernt eines. Für Programmierer und Skripte: siehe „Für Entwickler“
- Programme können melden, dass ein Fenster Aufmerksamkeit braucht; sein Knopf wird hervorgehoben
- Auf Wunsch automatisches Ausblenden der Leiste
- Schrift wählbar, sonst die des Bildschirms
- Themes für das Aussehen, sechs liegen bei; eigene sind einfache Textdateien
- Hilfetexte: voller Fenstertitel bzw. ausgeschriebenes Datum, wenn die Maus stehen bleibt
- Icons im Startmenü, auf dem Startknopf und auf den Fensterknöpfen, dort auch für Programme, die nicht
  im Startmenü stehen (abschaltbar), und für Schubladen
- **AppDb**: eigenständiges Commodity, das die installierten Programme kennt, auch für andere
  Programme nutzbar (siehe unten)
- **AppDbEditor**: Fenster zum Hinzufügen, Bearbeiten und Löschen der Einträge des Startmenüs, als Baum nach Kategorien
- **AppRun**: Shell-Befehl zum Auflisten und Starten von Programmen, legt Einträge an und löscht sie
- **AppScan**: Shell-Befehl, der Schubladen nach bekannten Programmen durchsucht und sie ins Startmenü aufnimmt
- **Applets**: kleine Programme mit einem Symbol neben der Uhr; welche starten und in welcher Reihenfolge
  sie stehen, ist einstellbar. **NetStatus** zeigt, ob eine Netzwerkverbindung besteht,
  **SysMeter** CPU-Auslastung und Speicher; **PolarClock** und **BinaryClock** sind Uhren,
  **ClipHistory** merkt sich die zuletzt kopierten Texte, **Notes** ist ein Notizzettel, **Screenshot** nimmt Bildschirmfotos auf

## Voraussetzungen

- AmigaOS 3.2 (intuition.library V47)
- empfohlen: `screennotify.library` 1.0 von Stefan Becker (Aminet, *ScreenNotify*) in `LIBS:`. Damit
  schließt sich die Leiste mit dem Workbench-Bildschirm und öffnet sich danach wieder. Ohne die
  Library hält die laufende Leiste den Bildschirm offen.

## Installation

Das Skript `Install` im Archiv kennt zwei Arten der Installation und zeigt vor dem Kopieren, was wohin kommt:

| Teil | im System verteilt | alles in einer Schublade |
|---|---|---|
| BenchBar | `SYS:WBStartup` oder Schublade nach Wahl | Schublade `BenchBar` |
| BenchBarPrefs | `SYS:Prefs` | ebenso |
| AppDbEditor | `SYS:Tools` | ebenso |
| AppDb, auf Wunsch AppRun und AppScan | `C:` | ebenso |
| `KnownPrograms` (Liste für AppDbEditor und AppScan) | `S:` | ebenso |
| Applets | `SYS:Tools/Applets` | `BenchBar/Applets` |
| Themes | `ENVARC:BenchBar/Themes` | `BenchBar/Themes` |
| Kataloge | `LOCALE:Catalogs` | `BenchBar/Catalogs` |
| Einträge des Startmenüs | `SYS:S/Applications` | `SYS:S/Applications` |

Mit einer Schublade kommt für den automatischen Start nur ein Icon nach `SYS:WBStartup`; die Einstellungen liegen immer in
`ENVARC:BenchBar`. Vorhandene Einträge und Themes bleiben erhalten.
Am Ende bietet das Skript an, Schubladen nach bekannten Programmen zu durchsuchen und sie ins Startmenü einzutragen.

## Benutzung

```
Run >NIL: BenchBar [INTERVAL <ms>]
```

| Option | Bedeutung |
|---|---|
| `INTERVAL` | Abstand in Millisekunden, in dem die Leiste nach geänderten Fenstern sieht (50–5000, Vorgabe 250); größere Werte entlasten langsame Rechner |

Beenden: über das Menü der Leiste, BenchBar ein zweites Mal starten, in Exchange oder mit `Break` (Ctrl-C). Versteckte Fenster werden dabei
wieder angezeigt.

## Einstellungen

**BenchBarPrefs** ändert die Einstellungen in einem Fenster. Es öffnet sich über das
Menü der Leiste (Rechtsklick auf den Startknopf), wenn es im selben Verzeichnis oder in `SYS:Prefs` liegt. Mit
`BenchBarPrefs.desktop` aus `Applications` erscheint es auch im Startmenü (nur in `SYS:Prefs`). Der Reiter „Über“ zeigt Version und Lizenz.

Die Einstellungen stehen in der Textdatei `ENV:BenchBar/BenchBar.prefs`, dauerhaft in
`ENVARC:BenchBar/BenchBar.prefs`. Änderungen in `ENV:` wirken sofort.

```
AlwaysOnTop=yes
Interval=250
```

| Schlüssel | Bedeutung | Vorgabe |
|---|---|---|
| `AlwaysOnTop` | `yes`: Die Leiste bleibt vor allen Fenstern. `no`: Fenster dürfen sie verdecken; sie kommt nach vorn, wenn die Maus unter ihr den Bildschirmrand berührt | `yes` |
| `AutoHide` | Leiste ausblenden, solange sie nicht benutzt wird; sie kommt wieder, wenn die Maus unter ihr den Bildschirmrand berührt | `no` |
| `Interval` | wie das Argument `INTERVAL`, das Vorrang hat | `250` |
| `BarWidth` | Breite der Leiste in Prozent des Bildschirms (20–100; für Startknopf und Uhr bleibt immer Platz) oder `auto`: so breit wie ihr Inhalt | `theme` (`100`) |
| `BarPosition` | Ausrichtung einer schmaleren Leiste: `left`, `center` oder `right`; gilt nur mit eigener `BarWidth` | `theme` (`left`) |
| `ButtonContent` | was Startknopf und Fensterknöpfe zeigen: `both` (Symbol und Text), `icons` oder `text` | `theme` (`both`) |
| `MenuIcons` | Icons im Startmenü | `theme` (`yes`) |
| `ButtonWidth` | größte Breite eines Fensterknopfs in Zeichen (4–80) | `theme` (`20`) |
| `GroupWindows` | Fenster desselben Programms teilen sich einen Knopf: `never` (nie), `full` (wenn sie nicht mehr passen) oder `always` (immer) | `theme` (`never`) |
| `Font` | Schrift mit Höhe, z. B. `helvetica.font/13`; leer: die Schrift des Bildschirms | `theme` (leer) |
| `Theme` | Aussehen: Name einer Datei in der Schublade `Themes` neben BenchBar oder in `ENVARC:BenchBar/Themes`, oder ihr Pfad, siehe [Themes](#themes); leer: die Farben des Bildschirms | leer |
| `Clock` | Uhr am rechten Rand der Leiste | `yes` |
| `ClockDate` | Datum in der Uhr | `no` |
| `MenuKey` | Taste, die das Startmenü öffnet und schließt, in der Schreibweise der Commodities (z. B. `lcommand space`); leer: keine | `ctrl esc` |
| `WindowKey` | Taste, die das nächste sichtbare Fenster aktiviert, mit Shift das vorige; Schreibweise wie `MenuKey` | `ctrl tab` |
| `Switcher` | solange die Umschalttaste (z. B. Ctrl) von `WindowKey` gehalten wird, erscheinen alle Fenster mit großen Icons, auch versteckte | `yes` |
| `Hints` | Hilfetexte, wenn die Maus auf einem Fensterknopf oder der Uhr stehen bleibt | `yes` |
| `QuickLaunch` | Schnellstart: `yes` (neben dem Startknopf), `merged` (bei den Fenstern: ein Klick startet das Programm, danach steht sein Fenster an diesem Platz) oder `no` | `theme` (`yes`) |
| `Symbols` | Symbole anderer Programme neben der Uhr; ohne sie startet die Leiste auch keine Applets | `yes` |
| `Applets` | Applets, die mit der Leiste starten, in der Reihenfolge ihrer Symbole, durch Kommas getrennt; ein `-` vor dem Namen: nicht starten, aber den Platz merken | leer |
| `ProgramIcons` | Fensterknöpfe von Programmen, die nicht im Startmenü stehen, zeigen das Icon der Programmdatei | `yes` |
| `Attention` | Fenster hervorheben, für die ihr Programm Aufmerksamkeit verlangt | `yes` |
| `RecentApps` | zuletzt benutzte Programme oben im Startmenü; `no` löscht auch die gemerkte Liste | `yes` |
| `RecentCount` | wie viele davon (1–10) | `5` |

## Themes

Ein Theme ist eine Textdatei, die Farben, Rahmen, Textstil (fett, kursiv, Schatten, Outline) und Abstände
von Leiste, Startmenü, Kontextmenüs, Kalender und Hilfetexten festlegt, dazu die Größe der Icons und Symbole (16, 24
oder 32), die Zahl auf Knöpfen mehrerer Fenster, eine Markierung
(Punkt oder Strich) für laufende Programme beim zusammengefassten Schnellstart und Hintergrundmuster für Leiste, Startmenü und Suchfeld. Knöpfe
und Menüs können durchscheinen (Menüs nur mit mehr als 256 Farben). Ausgewählt wird es in
BenchBarPrefs. Ein Theme kann außerdem Breite und
Ausrichtung der Leiste, Inhalt, Breite und Gruppierung der Knöpfe, Schnellstart, Icons im Startmenü und die Schrift
vorschlagen. Das gilt überall dort, wo in BenchBarPrefs „Wie Theme“ eingestellt ist (in der Datei `theme`,
die Vorgabe); in Klammern steht in der Tabelle der Wert, falls das Theme nichts vorschlägt. Mitgeliefert werden
`Classic95`, `Midnight`, `Lagoon`, `Weave`, `Glass` und `Dock` (große Symbole in der Mitte des Bildschirms, so breit wie nötig).

Für ein eigenes Theme `Example.theme` in der Schublade der Themes kopieren: Darin sind alle Schlüssel
beschrieben. Schon eine Zeile genügt, alles andere bleibt, wie es ohne Theme ist:

```
[Bar]
Background=#8090A0
```

Jede gespeicherte Änderung der Datei ist sofort zu sehen.

## Startmenü und AppDb

Die Programme stehen als `.desktop`-Dateien in `SYS:S/Applications`, angelehnt an den
[Standard von freedesktop.org](https://specifications.freedesktop.org/desktop-entry/latest/).
Für die Voreinsteller und die Programme aus `System`, `Tools` und `Utilities` von AmigaOS 3.2 liegen sie im
Archiv in `Applications`, einfach dorthin kopieren (der Installer erledigt das). Nicht dabei sind Commodities
und Programme ohne eigenes Fenster. Was nicht installiert ist, erscheint nicht im Menü.

Am einfachsten geht das mit **AppDbEditor**: das Icon des Programms von der Workbench auf das Fenster
ziehen (oder „Hinzufügen...“ wählen), Name und Kategorie angeben, fertig. Auch Projekt-Icons gehen.
Im Dialog ersetzt ein Icon, das auf die Zeile „Icon“ gezogen wird, das Bild des Eintrags.
Änderungen erscheinen sofort im Startmenü. Kommentare, Übersetzungen und weitere Schlüssel einer
Datei bleiben erhalten. Eine Datei darf mehrere Kategorien nennen; im Startmenü und im
Editor zählt die erste Hauptkategorie. `AppDbEditor <Pfad>` bearbeitet ein anderes Verzeichnis.

**Programme suchen...** im AppDbEditor durchsucht eine Schublade oder ein Laufwerk samt allen Schubladen darin nach bekannten
Programmen, die noch keinen Eintrag haben. Eingetragen wird, was ein Häkchen hat. Die bekannten Programme stehen in der
Liste von AppScan (siehe unten).

Die Dateien lassen sich auch von Hand schreiben:

```
[Desktop Entry]
Type=Application
Name=Clock
Name[deutsch]=Uhr
Exec=SYS:Utilities/Clock
Categories=Utility;
```

| Schlüssel | Bedeutung |
|---|---|
| `Name`, `GenericName`, `Comment` | Texte, übersetzbar mit dem Namen der Sprache aus Locale |
| `Exec` | Programm mit Argumenten; Argumente mit Leerzeichen in `"` |
| `Icon` | `.info`-Datei oder Bild (Datatypes); ohne Laufwerk ab dem Verzeichnis der `.desktop`-Dateien. Ohne Angabe das Icon des Programms |
| `Path` | aktuelles Verzeichnis (Shell-Start), sonst die Schublade des Programms |
| `TryExec` | Eintrag nur zeigen, wenn diese Datei existiert |
| `Categories` | Untermenü: `Utility`, `Development`, `Education`, `Game`, `Graphics`, `Network`, `Office`, `Science`, `AudioVideo`, `System`, `Settings` |
| `Terminal` | `true`: in einem Konsolenfenster starten |
| `NoDisplay`, `Hidden` | `true`: nicht im Menü zeigen bzw. ganz ignorieren |
| `StartupWMClass` | Name des Programms, dem die Fenster gehören, falls er von `Exec` abweicht (für das Icon auf dem Fensterknopf) |
| `X-Amiga-WindowTitle` | AmigaDOS-Muster für die Fenstertitel, wenn der Name nicht hilft |
| `X-Amiga-Launch` | `Workbench`: wie per Doppelklick (Tooltypes, Stack aus dem Icon, ohne Argumente), `Shell`: als Befehl. Ohne Angabe Workbench, wenn das Programm ein Icon und `Exec` keine Argumente hat |
| `X-Amiga-QuickLaunch` | `true`: Icon im Schnellstart neben dem Startknopf |
| `X-Amiga-QuickLaunchPosition` | Platz im Schnellstart (ab 1); ohne Angabe hinten, nach Namen |

Die Dateien sind ISO-8859-1, nicht UTF-8. BenchBar startet AppDb selbst, wenn es im selben
Verzeichnis oder in `C:` liegt. Beenden lässt es sich in Exchange.

| Befehl | Wirkung |
|---|---|
| `Run >NIL: AppDb [DRAWER <Pfad>]` | starten, auf Wunsch mit einem anderen Verzeichnis |
| `AppDb RESCAN` | Dateien neu einlesen, falls das Dateisystem Änderungen nicht meldet |
| `AppDb CHECK` | fehlerhafte Dateien auflisten |
| `AppDb QUIT` | beenden |

**AppRun** startet Programme aus der Shell und aus Skripten und nimmt sie ins Startmenü auf, zum Beispiel
am Ende einer Installation:

| Befehl | Wirkung |
|---|---|
| `AppRun <Name>` | startet ein Programm; `<Name>` ist der Name der Datei ohne `.desktop` oder der angezeigte Name, mit Leerzeichen in `"` |
| `AppRun LIST` | alle Programme auflisten, je Zeile Dateiname und angezeigter Name |
| `AppRun LIST CATEGORY Graphics` | nur eine Kategorie, benannt wie in den Dateien |
| `AppRun LIST FULL` | auch Programmdatei, Kategorien und Kommentar |
| `AppRun REGISTER <Pfad>` | nimmt ein Programm oder ein Projekt mit Icon ins Startmenü auf, sofern es noch keinen Eintrag hat; Name ist der Dateiname, Kategorie „Sonstige“ |
| `AppRun REGISTER <Pfad> NAME <Name> CATEGORY Office` | dasselbe mit Name und Kategorie; möglich sind `Utility`, `Development`, `Education`, `Game`, `Graphics`, `Network`, `Office`, `Science`, `AudioVideo`, `System`, `Settings` und `Other`, auch die Namen im englischen Startmenü wie `Internet` |
| `AppRun REGISTER <Pfad> REPLACE` | legt einen vorhandenen Eintrag neu an, alles andere in seiner Datei geht verloren |
| `AppRun UNREGISTER <Name>` | löscht einen Eintrag, das Programm selbst bleibt; `<Name>` wie oben oder der Pfad des Programms. Passen mehrere Einträge, werden sie nur aufgelistet |
| `AppRun RESCAN` | Dateien neu einlesen |

AppDb wird bei Bedarf gestartet, mit `NOSTART` nicht. Rückgabecodes: 0 bei Erfolg, 5 wenn es kein
solches Programm bzw. keinen Eintrag gibt oder `REGISTER` einen vorfindet, 10 bei anderen Fehlern.

**AppScan** durchsucht Schubladen und alle Schubladen darin nach bekannten Programmen mit Icon und trägt sie ein:

| Befehl | Wirkung |
|---|---|
| `AppScan <Schublade> [<Schublade> ...]` | trägt die Programme ein, die noch keinen Eintrag haben; von mehreren Kopien nur die oberste |
| `AppScan <Schublade> LIST` | zeigt nur, was eingetragen würde |
| `AppScan <Schublade> UNKNOWN` | gibt die Programme, die weder bekannt noch eingetragen sind, als Zeilen für die Liste aus |
| `AppScan <Schublade> DATABASE <Datei>[,<Datei> ...]` | benutzt nur diese Listen statt der üblichen, die erste hat Vorrang; mit `LIST` und `UNKNOWN` kombinierbar |

Die bekannten Programme stehen in der Textdatei `KnownPrograms`, eines je Zeile: Dateiname (auch als Muster),
Kategorie und auf Wunsch ein anderer angezeigter Name. Eigene kommen in `KnownPrograms.user` in derselben Schublade oder in `S:`;
diese Zeilen haben Vorrang und bleiben bei Updates erhalten:

```
IBrowse;Internet
PPaint;Graphics;Personal Paint
MUI/MUI;Settings
Demos/#?;-
```

Schubladen vor dem Namen müssen ebenfalls passen; `-` steht für Programme, die nie eingetragen werden.
Rückgabecodes: 0 bei Erfolg, 5 wenn eine Schublade nicht lesbar war oder nach Ctrl-C, 10 bei anderen Fehlern.

Skripte erreichen AppDb über den ARexx-Port `APPDB` mit `LIST [Stem]`, `LAUNCH <Name>`, `RESCAN` und
`QUIT`. `<Name>` ist der Name der Datei ohne `.desktop`:

```rexx
/* */
ADDRESS APPDB
LIST apps.
DO i = 0 TO apps.COUNT - 1
   SAY apps.i.ID '-' apps.i.NAME
END
LAUNCH 'Clock'
```

Eigene Programme benutzen AppDb über `appdb.h` (siehe „Für Entwickler“).

## Applets

Applets liegen in der Schublade `Applets` neben BenchBar oder in `SYS:Tools/Applets`. Auf der Seite
„Applets“ von BenchBarPrefs schaltet ein Häkchen sie ein; „Nach oben“ und „Nach unten“ ändern die
Reihenfolge, das oberste steht ganz links. Eingeschaltete Applets starten und enden mit der Leiste.
Symbole anderer Programme folgen dahinter, nach Namen sortiert.

Ein eigenes Applet ist ein Programm mit einem Symbol (`benchbar.h`, siehe „Für Entwickler“), das so heißt wie seine Datei.

Alle mitgelieferten Applets laufen auch ohne Eintrag in BenchBarPrefs, gestartet aus der Shell oder von der
Workbench. Optionen sind Tooltypes des Icons oder Argumente in der Shell, die Vorrang haben:

| Option | Bedeutung | Vorgabe |
|---|---|---|
| `CLICK=<Befehl>` | AmigaDOS-Befehl für einen Klick auf das Symbol, mit vollem Pfad des Programms | neu abfragen, bei ClipHistory und Screenshot das Menü, bei Notes das Fenster öffnen |
| `INTERVAL=<Sekunden>` | nur NetStatus und SysMeter: Abstand zwischen zwei Abfragen | `5` bzw. `2` |

### PolarClock und BinaryClock

Zwei Uhren, der Hilfetext nennt Datum und Uhrzeit. Wer damit die Uhr der Leiste ersetzen will, schaltet
diese in BenchBarPrefs ab.

- **PolarClock** füllt zwei Ringe im Uhrzeigersinn: außen die Minuten, innen die Stunden (zwölf Stunden
  sind ein voller Ring).
- **BinaryClock** zeigt die vier Ziffern von HH:MM als Spalten von Punkten, die von unten nach oben 1, 2, 4
  und 8 zählen.

Ihre Farben sind weitere Optionen, als `#RRGGBB` oder `none` für durchsichtig:

| Option | Bedeutung | Vorgabe |
|---|---|---|
| `HOURCOLOR` | Stunden | `#FFD040` |
| `MINUTECOLOR` | Minuten | `#60D0FF` |
| `OFFCOLOR` | leere Teile der Ringe, dunkle Punkte | `#505060` |
| `GROUNDCOLOR` | Hintergrund | `#101018` |

### NetStatus

NetStatus zeigt neben der Uhr, ob eine Netzwerkverbindung besteht. Der Hilfetext nennt die
Schnittstelle und ihre Adresse, das Kontextmenü bietet „Neu abfragen“ und „Beenden“. „Verbunden“
heißt, dass eine Schnittstelle aktiv ist und eine Adresse hat; ob das Internet erreichbar ist, wird
nicht geprüft.

### SysMeter

Drei Balken zeigen von links nach rechts die Auslastung der CPU, das belegte Chip-RAM und das belegte
Fast-RAM; ohne Fast-RAM sind es zwei. Ab 85 % wird der CPU-Balken rot. Der Hilfetext nennt die Zahlen. Die
Auslastung wird mit Stichproben gemessen, das Applet belastet den Rechner also kaum.

Farben, geschrieben wie bei den Uhren:

| Option | Bedeutung | Vorgabe |
|---|---|---|
| `CPUCOLOR` | CPU | `#60F080` |
| `HIGHCOLOR` | CPU bei hoher Last | `#FF5048` |
| `CHIPCOLOR` | Chip-RAM | `#60D0FF` |
| `FASTCOLOR` | Fast-RAM | `#FFD040` |
| `OFFCOLOR` | leerer Teil der Balken | `#505060` |
| `GROUNDCOLOR` | Rahmen | `#101018` |

### ClipHistory

ClipHistory merkt sich die letzten sechs Texte, die in die Zwischenablage kopiert wurden. Ein Klick auf das
Symbol zeigt ihre Anfänge, der neueste steht oben; der gewählte Text kommt wieder in die Zwischenablage und
lässt sich einfügen. „Verlauf leeren“ vergisst alle.

Die Texte stehen nur im Speicher und sind nach dem Ende des Applets weg. Bilder und Texte über 32 KB werden
nicht gemerkt.

### Notes

Ein Klick auf das Symbol öffnet ein kleines Fenster für Notizen, ein weiterer schließt es. Es gibt genau
einen Text, der von selbst gespeichert wird: beim Schließen des Fensters und sobald ein anderes Fenster aktiv
wird. Der Hilfetext des Symbols zeigt seinen Anfang. Größe und Position des Fensters bleiben erhalten.

Der Text ist die einfache Textdatei `ENVARC:BenchBar/Notes`. Leere Zeilen am Ende werden nicht gespeichert.

| Option | Bedeutung | Vorgabe |
|---|---|---|
| `BORDERLESS` | `YES`: Fenster ohne Titel und Rahmen, immer am Symbol; die Größe ändert man an der linken und oberen Kante | `NO` |

### Screenshot

Ein Klick auf das Symbol öffnet ein Menü: der ganze Workbench-Bildschirm, sofort oder in 5 Sekunden (genug,
um ein Menü zu öffnen), oder ein Bereich. Für einen Bereich steht der Bildschirm still, und man zieht mit der
Maus einen Rahmen auf; Esc oder die rechte Maustaste bricht ab.

Die Bilder werden ohne Nachfrage als `Screenshot-001.iff` und so weiter gespeichert (IFF ILBM, auf
Bildschirmen mit mehr als 256 Farben mit 24 Bit). Die Lampe der Kamera zeigt das Ergebnis: grün für
gespeichert, rot für einen Fehler. Der Hilfetext nennt den Namen oder den Grund. Der Mauszeiger ist nicht im
Bild.

| Option | Bedeutung | Vorgabe |
|---|---|---|
| `DRAWER` | Schublade für die Bilder; sie wird angelegt, wenn es sie nicht gibt | `SYS:Screenshots` |

## ARexx

Skripte erreichen die Leiste über den ARexx-Port `BENCHBAR`:

| Befehl | Wirkung |
|---|---|
| `SYMBOL SET <Name> [IMAGE <Datei>] [HINT <Text>] [COMMAND <Befehl>]` | zeigt ein Symbol neben der Uhr oder ändert, was angegeben ist; ein Klick darauf führt den AmigaDOS-Befehl aus |
| `SYMBOL REMOVE <Name>` | entfernt das Symbol |
| `ATTENTION <Programm> [OFF]` | hebt alle Fenster eines Programms hervor oder beendet das; genannt wird seine Desktop-Datei ohne `.desktop`, sein Name im Startmenü oder seine Programmdatei |

Argumente mit Leerzeichen stehen in `"`, Dateien und Programme brauchen den vollen Pfad. Ein Symbol
bleibt nach dem Ende des Skripts, bis es entfernt wird oder die Leiste endet. RC ist 0, 5, wenn es
das Symbol oder ein Fenster nicht gibt, und 10 bei anderen Fehlern.

```rexx
/* */
ADDRESS BENCHBAR
'SYMBOL SET "Backup" IMAGE "SYS:Utilities/Clock.info" HINT "Backup läuft"'
ADDRESS COMMAND 'Copy Work: Backup: ALL QUIET'
'SYMBOL REMOVE "Backup"'
'ATTENTION Shell'
```

## Für Entwickler

Die Schublade `Developer` des Archivs enthält alles für eigene Programme, Applets und Skripte:

| Datei | Inhalt |
|---|---|
| `BenchBar.guide` | Beschreibung aller Schnittstellen von BenchBar und AppDb, auch der ARexx-Ports (englisch) |
| `C/` | Header und die Client-Module `benchbar_client.c` und `appdb_client.c` zum Mitübersetzen |
| `Examples/` | `SymbolTest` (Symbol mit Menü, für die Shell) mit Quelltext und `Symbol.rexx` |

Im Repository liegen diese Dateien in `api/`, `appdb/include/` und `appdb/client/`; `make guide` erzeugt den
Guide (braucht Doxygen).

## Bekanntes Verhalten

Wird der Workbench-Bildschirm geschlossen und neu geöffnet (z. B. beim Wechsel des
Bildschirmmodus), sind versteckte Fenster danach wieder sichtbar.

## Bauen

Braucht bebbos amiga-gcc und das NDK 3.2 unter `/opt/amiga`.

```
git submodule update --init
make          # bin/
make check    # Host-Tests
make dist     # dist/BenchBar.lha
```

## Autor

**André Gewert**  
Elisenstraße 4  
23554 Lübeck  
[agewert@ubergeek.de](mailto:agewert@ubergeek.de) · [www.ubergeek.de](https://www.ubergeek.de)

Wer sich bedanken oder mich unterstützen möchte, schickt mir bitte eine Postkarte an die
genannte Adresse.

Der Code wurde weitgehend mit [Claude Code](https://claude.com/claude-code) (Anthropic)
geschrieben. Konzept, Entscheidungen und Tests auf dem Amiga: André Gewert.

## Lizenz

MIT, siehe `LICENSE`. Copyright (c) 2026 André Gewert
