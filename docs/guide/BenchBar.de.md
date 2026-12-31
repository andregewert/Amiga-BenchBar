# BenchBar

BenchBar ist eine Taskleiste mit Startmenü für die Workbench von AmigaOS 3.2.

Dies ist das Handbuch. Es beschreibt das Programm vom ersten Start bis zu den Optionen jedes Applets und am Ende, wie eigene Programme, Applets und Skripte mit BenchBar zusammenarbeiten.

Wer BenchBar gerade installiert hat, kommt mit diesen Seiten aus: [Die Leiste](#die-leiste), [Das Startmenü](#das-startmenü) und [Programme hinzufügen](#programme-hinzufügen).

## Überblick

BenchBar besteht aus mehreren Programmen:

| Programm | Aufgabe |
|---|---|
| BenchBar | die Leiste selbst mit Startmenü, Schnellstart, Uhr und Symbolen |
| BenchBarPrefs | ändert die Einstellungen, siehe [Einstellungen](#einstellungen) |
| AppDb | ein Commodity, das die startbaren Programme kennt; auch andere Programme können es fragen |
| AppDbEditor | legt Einträge des Startmenüs an, ändert und löscht sie |
| AppRun | Shell-Befehl: startet Programme, legt Einträge an und löscht sie |
| AppScan | Shell-Befehl: durchsucht Schubladen nach bekannten Programmen |
| Applets | kleine Programme mit einem Symbol neben der Uhr, siehe [Applets](#applets) |

BenchBar arbeitet nur auf dem Workbench-Bildschirm. Es verändert das System nicht durch Patches, und es zeichnet alles selbst, damit [Themes](#themes) das ganze Aussehen ändern können.

## Installation

Voraussetzungen:

- AmigaOS 3.2
- empfohlen: `screennotify.library` 1.0 von Stefan Becker (Aminet, ScreenNotify) in `LIBS:`. Damit schließt sich die Leiste zusammen mit dem Workbench-Bildschirm und öffnet sich danach wieder. Ohne sie hält die laufende Leiste den Bildschirm offen, zum Beispiel beim Ändern des Bildschirmmodus.

Starten Sie das Skript `Install`. Es stellt einige Fragen und zeigt, was wohin kommt, bevor etwas kopiert wird. Am Ende bietet es an, Ihre Schubladen nach bekannten Programmen zu durchsuchen und sie ins Startmenü einzutragen.

Um BenchBar ohne Installation auszuprobieren, kopieren Sie die Dateien der Schublade `Applications` nach `SYS:S/Applications` und starten BenchBar aus seiner Schublade.

### Was wohin kommt

Der Installer kennt zwei Arten der Installation: BenchBar in einer eigenen Schublade namens BenchBar oder im System verteilt. Vorgeschlagen wird die eigene Schublade, denn so liegt fast alles an einem Ort und lässt sich leicht wieder entfernen. Ist BenchBar schon im System verteilt, schlägt der Installer das wieder vor. Das benötigte AppDb kommt in beiden Fällen ins System.

| Teil | Im System | In eigener Schublade |
|---|---|---|
| BenchBar | `SYS:WBStartup` oder nach Wahl | `BenchBar` |
| BenchBarPrefs | `SYS:Prefs` | `BenchBar` |
| AppDbEditor | `SYS:Tools` | `BenchBar`, aber `SYS:Tools`, wenn er dort schon ist |
| AppDb, AppRun, AppScan | `C:` | `C:` |
| KnownPrograms | `S:` | `S:` |
| Applets | `SYS:Tools/Applets` | `BenchBar/Applets` |
| Themes | `ENVARC:BenchBar/Themes` | `BenchBar/Themes` |
| Kataloge | `LOCALE:Catalogs` | `BenchBar/Catalogs`, die von AppDb in `LOCALE:Catalogs` |
| Handbücher von BenchBar und AppDb | `LOCALE:Help` | `BenchBar` |
| Startmenü-Einträge | `SYS:S/Applications` | `SYS:S/Applications` |

Bei einer eigenen Schublade kommt nur ein Icon für den automatischen Start nach `SYS:WBStartup`. AppDb liegt immer in `C:`, denn auch andere Programme benutzen es, und es gibt es auch als eigenes Paket. Ist schon eine neuere Version installiert, bleibt sie. Die Einstellungen liegen immer in `ENVARC:BenchBar`. Bei einer neuen Version bleiben vorhandene Einträge, Themes und Icons der Applets erhalten.

### Starten und beenden

BenchBar startet über sein Icon, aus `SYS:WBStartup` oder aus der Shell:

```
Run >NIL: BenchBar [INTERVAL <ms>]
```

`INTERVAL` ist der Abstand in Millisekunden, in dem die Leiste nach geänderten Fenstern sieht (50 bis 5000). Er hat Vorrang vor der gleichnamigen [Einstellung](#seite-leiste).

Zum Beenden wählen Sie „BenchBar beenden“ im Menü der Leiste, starten BenchBar ein zweites Mal oder benutzen Exchange oder `Break`. Versteckte Fenster werden dabei wieder angezeigt.

## Die Leiste

Von links nach rechts zeigt die Leiste den Startknopf, die Icons des Schnellstarts, je Fenster einen Knopf, die Symbole von Applets und anderen Programmen und die Uhr.

Bleibt die Maus auf etwas stehen, erscheint ein Hilfetext: der volle Titel eines Fensters, der Name eines Schnellstart-Icons, das ausführliche Datum oder was ein Applet zu sagen hat.

### Fensterknöpfe

Das aktive Fenster hat einen hervorgehobenen Knopf. Die Knöpfe behalten ihre Reihenfolge, solange ihre Fenster offen sind.

- Ein Klick holt das Fenster nach vorn und aktiviert es.
- Ein Klick auf den Knopf des aktiven, unverdeckten Fensters versteckt das Fenster („minimiert“ es). Ein weiterer Klick zeigt es wieder.
- Versteckte Fenster haben einen eingelassenen Knopf.
- Ein Knopf, der seine Farbe wechselt, gehört zu einem Fenster, das Aufmerksamkeit braucht. Das müssen die Programme selbst melden, siehe [Für Entwickler](#für-entwickler).

Sind Fenster [gruppiert](#seite-aussehen), teilen sich die Fenster desselben Programms einen Knopf, der ihre Anzahl zeigt. Ein Klick darauf öffnet die Liste der Fenster; eine Markierung darin zeigt ihren Zustand.

Icons der Workbench lassen sich auf der Leiste ablegen. Auf einem Fensterknopf holen sie das Fenster nach vorn. Auf einem Schnellstart-Icon starten sie das Programm mit diesen Dateien, sofern es welche annimmt.

### Menüs der rechten Maustaste

| Klick auf | Menü |
|---|---|
| einen Fensterknopf | Zeigen oder Verstecken, Nach hinten, Größe umschalten, Schließen |
| einen Knopf mehrerer Fenster | Alle zeigen, Alle verstecken, Alle schließen |
| ein Schnellstart-Icon | Starten, Eintrag bearbeiten, Nach links, Nach rechts, Aus dem Schnellstart entfernen |
| ein Symbol | das Menü des Applets; mit Shift: entfernt das Symbol |
| den Startknopf, die Uhr oder die freie Fläche | alle Fenster verstecken oder wieder zeigen, Startmenü bearbeiten, Einstellungen, BenchBar beenden |

### Fenster wechseln

`Ctrl` + `Tab` aktiviert das nächste Fenster, mit `Shift` das vorige. Dabei erscheinen alle Fenster mit großen Icons in der Mitte des Bildschirms, auch versteckte, solange `Ctrl` gedrückt bleibt.

- Jedes weitere `Tab` geht ein Fenster weiter. Auch die Maus kann wählen.
- Loslassen von `Ctrl` oder ein Klick wechselt zum Fenster.
- `Esc` bricht ab.

Ohne das Häkchen „Fensterumschalter: Popup zeigen“ auf der [Seite Leiste](#seite-leiste) wechselt jeder Druck sofort zum nächsten sichtbaren Fenster. Dort lässt sich auch die Taste ändern.

### Schnellstart

Häufig benutzte Programme können ein Icon neben dem Startknopf haben. Dorthin kommen sie auf drei Wegen:

- mit einem Rechtsklick auf das Programm im Startmenü, dann „Zum Schnellstart hinzufügen“
- mit dem Häkchen „Im Schnellstart zeigen“ im AppDbEditor
- mit dem Schlüssel `X-Amiga-QuickLaunch` in der [Desktop-Datei](#desktop-dateien)

Mit der Einstellung „Bei den Fenstern“ teilen sich ein Programm und seine Fenster einen Platz in der Leiste: Der erste Klick startet das Programm, danach steht das Fenster am Platz des Icons. Manche Themes markieren laufende Programme mit einem Punkt oder Strich.

### Uhr und Kalender

Die Uhr folgt dem Format der Locale-Voreinstellungen, auf Wunsch mit Datum. Ein Klick darauf öffnet einen Kalender. Die Pfeile oder die Cursortasten wechseln den Monat, ein Klick auf den Namen des Monats führt zurück zu heute, `Esc` schließt ihn.

## Das Startmenü

Ein Klick auf den Startknopf oder `Ctrl` + `Esc` öffnet das Startmenü. Von oben nach unten enthält es

- die zuletzt benutzten Programme (abschaltbar),
- die Programme, nach Kategorien geordnet,
- „Ausführen...“ (das Fenster der Workbench für Befehle), „Einstellungen...“ und „Neustart...“.

Bedient wird es mit der Maus oder mit den Cursortasten, `Return` und `Esc`. Ein Rechtsklick auf ein Programm bietet an, es zu starten, seinen Eintrag zu bearbeiten und es zum Schnellstart hinzuzufügen.

### Suchen

Einfach lostippen, während das Menü offen ist. Die Suche sieht in allen Kategorien zugleich nach: zuerst in den Namen, dann in Beschreibungen und Namen der Programmdateien. Der beste Treffer ist ausgewählt, `Return` startet ihn. Die Cursortasten wählen einen anderen.

`Shift` + Cursor links oder rechts löscht den Text auf dieser Seite des Cursors. `Esc` beendet die Suche.

### Programme hinzufügen

Am einfachsten geht das mit AppDbEditor. Er öffnet sich über das Menü der Leiste („Startmenü bearbeiten...“) oder als „Programme“ bei den Voreinstellungen im Startmenü und zeigt alle Einträge als Baum der Kategorien.

- Ziehen Sie das Icon eines Programms von der Workbench auf das Fenster, oder wählen Sie „Hinzufügen...“.
- Name und Kategorie angeben, fertig. Das Startmenü ändert sich sofort.

Auch Icons von Projekten gehen, die Workbench öffnet sie mit ihrem Standardprogramm. Ein Icon, das auf die Zeile „Icon“ des Dialogs gezogen wird, wird zum Bild des Eintrags.

Ohne das Häkchen „Im Menü zeigen“ dient ein Eintrag nur dem Schnellstart und dem Icon auf Fensterknöpfen. Alle Felder erklärt das [Handbuch von AppDb](AppDb.guide).

### Programme suchen lassen

„Programme suchen...“ im AppDbEditor durchsucht eine Schublade oder ein Laufwerk samt allen Schubladen darin nach bekannten Programmen, die noch keinen Eintrag haben. Eingetragen wird, was ein Häkchen hat. Dasselbe leistet der Shell-Befehl AppScan, siehe [AppDb](#appdb).

## Einstellungen

BenchBarPrefs öffnet sich über „Einstellungen...“ im Menü der Leiste und im Startmenü. „Benutzen“ übernimmt die Einstellungen bis zum nächsten Neustart, „Speichern“ behält sie. Änderungen wirken sofort.

Wo „Wie Theme“ steht, entscheidet das [Theme](#themes). Schlägt es nichts vor oder gibt es keins, gilt die Vorgabe aus den Tabellen.

Die Namen in der ersten Spalte sind die der [Einstellungsdatei](#die-einstellungsdatei).

### Seite Aussehen

| Schlüssel | Bedeutung | Vorgabe |
|---|---|---|
| `Theme` | Aussehen von Leiste und Menüs: ohne (Farben des Bildschirms) oder aus einer Datei | ohne |
| `Font` | die Schrift des Bildschirms oder eine eigene | die des Bildschirms |
| `BarWidth` | Breite der Leiste in Prozent des Bildschirms (20 bis 100) oder automatisch: so breit wie ihr Inhalt | 100 |
| `BarPosition` | Ausrichtung einer schmaleren Leiste: links, Mitte oder rechts | links |
| `ButtonContent` | was Startknopf und Fensterknöpfe zeigen: Symbole und Text, nur Symbole oder nur Text | Symbole und Text |
| `ButtonWidth` | größte Breite eines Fensterknopfs in Zeichen (4 bis 80) | 20 |
| `GroupWindows` | Fenster desselben Programms teilen sich einen Knopf: nie, bei Platzmangel, immer | nie |
| `QuickLaunch` | aus, neben dem Startknopf oder bei den Fenstern, siehe [Schnellstart](#schnellstart) | neben dem Startknopf |
| `MenuIcons` | Icons im Startmenü | ja |

### Seite Leiste

| Schlüssel | Bedeutung | Vorgabe |
|---|---|---|
| `AlwaysOnTop` | Die Leiste bleibt vor allen Fenstern. Sonst dürfen Fenster sie verdecken; sie kommt nach vorn, wenn die Maus unter ihr den Bildschirmrand berührt | ja |
| `AutoHide` | Die Leiste blendet sich aus, solange sie nicht benutzt wird, und kommt wieder, wenn die Maus den Bildschirmrand berührt | nein |
| `Interval` | Abstand in Millisekunden, in dem sie nach geänderten Fenstern sieht (50 bis 5000); größere Werte entlasten langsame Rechner | 250 |
| `Clock` | Uhr am rechten Ende | ja |
| `ClockDate` | Datum in der Uhr | nein |
| `Hints` | Hilfetexte, wenn die Maus auf etwas stehen bleibt | ja |
| `Attention` | Fenster hervorheben, die Aufmerksamkeit brauchen | ja |
| `ProgramIcons` | Icons auf den Knöpfen von Programmen, die nicht im Startmenü stehen, aus der Programmdatei | ja |
| `WindowKey` | Taste für das nächste Fenster, mit Shift für das vorige | `ctrl tab` |
| `Switcher` | Fensterumschalter: ein Popup mit allen Fenstern zeigen, solange die Umschalttaste (etwa Ctrl) gehalten wird; sonst sofort wechseln | ja |

Tasten schreibt man wie bei allen Commodities, zum Beispiel `lcommand space`. Ein leeres Feld bedeutet: keine Taste.

### Seite Startmenü

| Schlüssel | Bedeutung | Vorgabe |
|---|---|---|
| `MenuKey` | Taste, die das Startmenü öffnet und schließt | `ctrl esc` |
| `RecentApps` | zuletzt benutzte Programme ganz oben; beim Abschalten wird auch die gemerkte Liste gelöscht | ja |
| `RecentCount` | wie viele davon (1 bis 10) | 5 |

### Seite Applets

„Applets erlauben“ zeigt die Symbole neben der Uhr. Ohne das Häkchen startet BenchBar auch keine Applets (Schlüssel `Symbols`, Vorgabe: ja).

Darunter stehen die gefundenen Applets. Ein Häkchen startet ein Applet zusammen mit der Leiste. „Nach oben“ und „Nach unten“ ändern die Reihenfolge, das erste steht ganz links (Schlüssel `Applets`: die Namen, durch Kommas getrennt; ein `-` vor dem Namen merkt den Platz, ohne das Applet zu starten).

„Einstellungen...“ oder ein Doppelklick auf ein Applet öffnet ein Fenster mit seinen [Optionen](#optionen-aller-applets). Das sind die Tooltypes seines Icons:

- Ein Häkchen schaltet einen Tooltype ein. Ohne Häkchen steht er im Icon in Klammern und wirkt nicht.
- Das Feld unter der Liste ändert den ausgewählten Tooltype, „Neu“ fügt einen hinzu, „Löschen“ entfernt ihn.
- „Speichern“ schreibt sofort das Icon, unabhängig von „Speichern“ und „Benutzen“ im Hauptfenster. Läuft das Applet und hat es in der gespeicherten Liste ein Häkchen, startet BenchBar es neu.

### Die Einstellungsdatei

Die Einstellungen stehen in der Textdatei `ENV:BenchBar/BenchBar.prefs`, dauerhaft in `ENVARC:BenchBar/BenchBar.prefs`. Änderungen in `ENV:` bemerkt BenchBar sofort. Eigene Kommentare darin lässt BenchBarPrefs stehen.

```
; BenchBar.prefs
AlwaysOnTop=yes
Theme=Midnight
BarWidth=theme
ButtonContent=both
GroupWindows=full
```

- Schalter sind `yes` oder `no`.
- `theme` bedeutet „Wie Theme“. Möglich ist das bei allen Schlüsseln der Seite Aussehen außer `Theme`.
- `BarWidth` kennt auch `auto`; `BarPosition` ist `left`, `center` oder `right`.
- `ButtonContent` ist `both`, `icons` oder `text`.
- `GroupWindows` ist `never`, `full` (bei Platzmangel) oder `always`.
- `QuickLaunch` ist `yes`, `no` oder `merged` (bei den Fenstern).
- `Font` ist ein Name mit Höhe, etwa `helvetica.font/13`.
- `Theme` ist der Name einer Datei in der Schublade der Themes oder ihr Pfad.

## Themes

Ein Theme ist eine Textdatei, die das Aussehen von Leiste, Menüs, Kalender und Hilfetexten beschreibt: Farben, Rahmen, Textstile, Abstände, Muster, durchscheinende Flächen und die Größe der Icons. Es kann auch Einstellungen vorschlagen, die gut dazu passen. Ausgewählt wird es auf der [Seite Aussehen](#seite-aussehen).

| Theme | Aussehen |
|---|---|
| `Classic95` | grau mit doppelten Rahmen und dunkelblauer Auswahl |
| `Midnight` | dunkel und flach, mit mehr Platz |
| `Lagoon` | blaugrün mit Textschatten und umrandetem Startknopf |
| `Weave` | eine dunkle gewebte Leiste und ein Menü auf Papier |
| `Glass` | durchscheinende Knöpfe und Menüs über Wasser |
| `Dock` | ein helles Dock mit großen Icons in der Mitte des Bildschirms |
| `DockDark` | dasselbe Dock in Dunkel |
| `Workbench13` | Weiß, Blau, Schwarz und Orange wie in Workbench 1.3; schlicht und schnell |
| `Boing` | Rot und Weiß vor dem violetten Gitter der Boing-Demo |
| `Carbon` | Kohlefaser mit Orange; Schnellstart bei den Fenstern |
| `Walnut` | dunkles Holz mit Messing und ein Menü auf Leinen |
| `Starlight` | ein Nachthimmel mit Violett |
| `Aluminium` | helles gebürstetes Metall mit ruhigem Blau |
| `Denim` | blaue Baumwolle mit orangen Nähten |

Durchscheinende Menüs brauchen einen Bildschirm mit mehr als 256 Farben. Bei wenigen Farben werden die nächstliegenden genommen.

Die Themes liegen in der Schublade `Themes` neben BenchBar oder in `ENVARC:BenchBar/Themes`.

### Ein eigenes Theme

Kopieren Sie `Example.theme` in der Schublade der Themes und wählen Sie die Kopie in BenchBarPrefs. Die Datei nennt alle Abschnitte und Schlüssel mit einer Erklärung (englisch), jeden mit einem `#` abgeschaltet.

Eine Zeile genügt, alles andere bleibt, wie es ohne Theme ist:

```
[Bar]
Background=#8090A0
```

BenchBar zeigt jede Änderung, sobald die Datei gespeichert ist. Lassen Sie sie also im Editor offen und sehen Sie bei der Arbeit auf die Leiste.

- `[Bar]`, `[StartButton]`, `[WindowButton]`, `[Clock]`, `[Menu]` und so weiter sind die Teile der Leiste. Die meisten übernehmen Fehlendes von `[Bar]` oder `[Menu]`.
- Ist nur `Background` angegeben, werden helle und dunkle Kanten berechnet.
- `[Settings]` enthält die Vorschläge, mit den Schlüsseln der [Einstellungsdatei](#die-einstellungsdatei).
- `Pattern` ist ein kleines Bild, das eine Fläche füllt. `Opacity` macht eine Farbe durchscheinend.

Diese Muster liegen in der Schublade `Patterns` bei den Themes. Jedes lässt sich mit jedem Theme benutzen, zum Beispiel mit `Pattern=Patterns/Marble.iff` im Abschnitt `[Bar]` oder `[Menu]`:

- dunkel: `Carbon.iff`, `Denim.iff`, `Stars.iff`, `Walnut.iff`, `Water.iff`, `Weave.iff`
- hell: `Aluminium.iff`, `Dots.iff`, `Grid.iff`, `Linen.iff`, `Marble.iff`, `Paper.iff`

`Background` sollte eine ähnliche Farbe haben. Sie dient für Schattierungen und falls das Bild fehlt.

## Applets

Applets sind kleine Programme mit einem Symbol neben der Uhr. Sie liegen in der Schublade `Applets` neben BenchBar oder in `SYS:Tools/Applets`. Welche mit der Leiste starten, wählt man auf der [Seite Applets](#seite-applets).

Sie laufen auch ohne das, gestartet aus der Shell oder von der Workbench. Jedes Applet hat „Beenden“ im Menü der rechten Maustaste. `Shift` + Rechtsklick entfernt das Symbol und beendet das Applet.

Programmierer können weitere hinzufügen, siehe [Eigene Applets](#eigene-applets).

### Optionen aller Applets

Optionen sind Tooltypes im Icon des Applets, auch wenn BenchBar es startet. In der Shell sind es Argumente, die Vorrang haben. Am einfachsten ändern Sie sie in BenchBarPrefs auf der [Seite Applets](#seite-applets).

Es geht auch auf der Workbench: Wählen Sie das Icon aus, öffnen Sie über das Menü das Fenster mit seinen Informationen und entfernen Sie dort die Klammern um den Tooltype, oder fügen Sie ihn hinzu. Danach muss das Applet neu gestartet werden.

| Tooltype | Bedeutung | Vorgabe |
|---|---|---|
| `CLICK=<Befehl>` | AmigaDOS-Befehl für einen Klick auf das Symbol, mit vollem Pfad des Programms, zum Beispiel `CLICK=SYS:Prefs/Time` | siehe Applet |
| `INTERVAL=<Sekunden>` | nur NetStatus, SysMeter und HeraldCenter: Abstand zwischen zwei Abfragen | 5, 2 bzw. 3 |
| `DONOTWAIT` | für die Workbench, wenn das Applet in `SYS:WBStartup` liegt: nicht auf sein Ende warten | gesetzt |

Farben schreibt man als `#RRGGBB` oder `none` für durchsichtig.

### PolarClock und BinaryClock

Zwei Uhren. PolarClock füllt zwei Ringe im Uhrzeigersinn: außen die Minuten, innen die Stunden; zwölf Stunden sind ein voller Ring. BinaryClock zeigt die vier Ziffern von HH:MM als Spalten von Punkten, die von unten nach oben 1, 2, 4 und 8 zählen.

Soll eine davon die Uhr der Leiste ersetzen, schalten Sie diese auf der [Seite Leiste](#seite-leiste) ab.

- Hilfetext: Datum und Uhrzeit, zum Beispiel „28.12.2026, 10:42“, im Format der Locale-Voreinstellungen.
- Klick: öffnet das Menü.
- Menü: Uhrzeit einstellen (startet den Voreinsteller `SYS:Prefs/Time`), Beenden.
- Weitere Tooltypes: `CLICK`.

| Tooltype | Bedeutung | Vorgabe |
|---|---|---|
| `HOURCOLOR` | Stunden | `#FFD040` |
| `MINUTECOLOR` | Minuten | `#60D0FF` |
| `OFFCOLOR` | leere Teile der Ringe, dunkle Punkte | `#505060` |
| `GROUNDCOLOR` | Hintergrund | `#101018` |

### NetStatus

Zeigt, ob eine Netzwerkverbindung besteht. „Verbunden“ heißt, dass eine Schnittstelle aktiv ist und eine Adresse hat; ob das Internet erreichbar ist, wird nicht geprüft. Den TCP/IP-Stack startet das Applet nie von sich aus.

- Hilfetext: der Zustand, mit jeder Schnittstelle und ihrer Adresse: „Verbunden - eth0: 192.168.1.20“. Die anderen Zustände sind „Nicht verbunden“, „TCP/IP läuft nicht“ und „TCP/IP läuft, Zustand unbekannt“ (der Stack beantwortet die Frage nicht).
- Klick: fragt sofort neu ab.
- Menü: Neu abfragen, Beenden.
- Tooltypes: `CLICK` und `INTERVAL` (5 Sekunden).

Mit `CLICK` kann ein Klick stattdessen das Programm öffnen, das die Verbindung verwaltet:

| Netzwerk | Tooltype |
|---|---|
| Commodity Network von Individual Computers (iComp) | `CLICK=SYS:WBStartup/Network` |
| Roadshow mit Roadie | `CLICK=SYS:WBStartup/Roadie` |

Liegt das Programm woanders, passen Sie den Pfad an.

### SysMeter

Drei Balken zeigen von links nach rechts die Auslastung der CPU, das belegte Chip-RAM und das belegte Fast-RAM. Ohne Fast-RAM sind es zwei. Ab 85 Prozent wird der Balken der CPU rot. Die Auslastung wird mit Stichproben gemessen, das Applet belastet den Rechner also selbst kaum.

- Hilfetext: die Zahlen: „CPU 35 %, Chip 1.200 von 2.048 KB frei, Fast 38 von 64 MB frei“. Das Tausendertrennzeichen ist das der Locale-Voreinstellungen.
- Klick: fragt sofort neu ab.
- Menü: Beenden.
- Weitere Tooltypes: `CLICK` und `INTERVAL` (2 Sekunden).

| Tooltype | Bedeutung | Vorgabe |
|---|---|---|
| `CPUCOLOR` | CPU | `#60F080` |
| `HIGHCOLOR` | CPU bei hoher Last | `#FF5048` |
| `CHIPCOLOR` | Chip-RAM | `#60D0FF` |
| `FASTCOLOR` | Fast-RAM | `#FFD040` |
| `OFFCOLOR` | leerer Teil der Balken | `#505060` |
| `GROUNDCOLOR` | Rahmen | `#101018` |

### ClipHistory

Merkt sich die letzten sechs Texte, die in die Zwischenablage kopiert wurden. Wählt man einen davon, kommt er wieder in die Zwischenablage und lässt sich einfügen.

Die Texte stehen nur im Speicher und sind nach dem Ende des Applets weg. Bilder und Texte über 32 KB werden nicht gemerkt.

- Hilfetext: „Zwischenablage:“ mit dem Anfang des neuesten Textes oder „Noch kein Text kopiert“. „Zwischenablage nicht verfügbar“ bedeutet, dass das Applet nicht arbeiten kann.
- Klick: öffnet das Menü.
- Menü: die Anfänge der Texte, der neueste zuerst, Verlauf leeren, Beenden.
- Tooltypes: `CLICK`.

### Notes

Ein Notizzettel. Ein Klick öffnet ein kleines Fenster, ein weiterer schließt es. Es gibt genau einen Text, und er wird von selbst gespeichert: beim Schließen des Fensters und sobald ein anderes Fenster aktiv wird. Das Fenster behält Größe und Position.

Der Text ist die einfache Textdatei `ENVARC:BenchBar/Notes`. Leere Zeilen am Ende werden nicht gespeichert.

- Hilfetext: der Anfang des Textes oder „Noch keine Notizen“.
- Klick: öffnet oder schließt das Fenster.
- Menü: Beenden. Das Fenster hat ein Menü „Bearbeiten“ mit den üblichen Tasten.
- Weitere Tooltypes: `CLICK`.

| Tooltype | Bedeutung | Vorgabe |
|---|---|---|
| `BORDERLESS` | `YES`: Fenster ohne Titel und Rahmen, immer am Symbol; die Größe ändert man an der linken und oberen Kante | `NO` |

### Screenshot

Speichert Bilder des Workbench-Bildschirms als `Screenshot-001.iff` und so weiter (IFF ILBM, auf Bildschirmen mit mehr als 256 Farben mit 24 Bit). Der Mauszeiger ist nicht im Bild.

Für einen Bereich steht der Bildschirm still, und man zieht mit der Maus einen Rahmen auf; `Esc` oder die rechte Maustaste bricht ab. Die fünf Sekunden genügen, um ein Menü zu öffnen, das mit ins Bild soll.

- Hilfetext: „Bildschirmfoto aufnehmen“, danach „Gespeichert:“ mit dem Namen der Datei oder „Nicht gespeichert:“ mit dem Grund. Auch die Lampe der Kamera zeigt das: gelb beim Warten, grün für gespeichert, rot für einen Fehler.
- Klick: öffnet das Menü.
- Menü: Ganzer Bildschirm, Bereich auswählen, Ganzer Bildschirm in 5 Sekunden, Schublade öffnen (die mit den Bildern), Beenden.
- Weitere Tooltypes: `CLICK`.

| Tooltype | Bedeutung | Vorgabe |
|---|---|---|
| `DRAWER` | Schublade für die Bilder; sie wird angelegt, wenn es sie nicht gibt | `SYS:Screenshots` |

### HeraldCenter

Zeigt, ob in der Zentrale von Herald ungelesene Meldungen liegen, und öffnet sie. [Herald](https://aminet.net/package/util/cdity/Herald) von Marcus Gerards ist ein Meldungsdienst für den Amiga und gehört nicht zu BenchBar. Das Applet startet ihn nicht; es bemerkt von selbst, wenn er läuft.

Die Sprechblase ist weiß mit drei Punkten, solange nichts ungelesen ist. Liegen ungelesene Meldungen vor, wird sie orange und zeigt ihre Zahl, ab zehn „9+“. Läuft Herald nicht, ist sie grau und leer.

- Hilfetext: die Zahl der ungelesenen Meldungen oder „Herald läuft nicht“.
- Klick: öffnet oder schließt die Zentrale.
- Menü: Zentrale öffnen, Beenden.
- Tooltypes: `CLICK` und `INTERVAL` (3 Sekunden).

## AppDb

Das Startmenü zeigt die Liste der startbaren Programme, die AppDb führt. Es ist kein Paketmanager: Verzeichnet ist nur, was ein Anwender startet. AppDb ist ein eigenes Projekt, das auch andere Programme benutzen, und hat ein eigenes [Handbuch](AppDb.guide). Es liegt neben diesem und auch unter https://github.com/andregewert/Amiga-AppDb. BenchBar startet AppDb selbst, wenn es nicht schon läuft.

Diese Befehle für die Shell gehören dazu:

| Befehl | Wirkung |
|---|---|
| `AppRun <Name>` | startet ein Programm aus dem Startmenü |
| `AppRun LIST` | listet alle Programme auf |
| `AppRun REGISTER <Pfad> CATEGORY <Kategorie>` | nimmt ein Programm ins Startmenü auf |
| `AppRun UNREGISTER <Name>` | löscht einen Eintrag, das Programm selbst bleibt |
| `AppScan <Schublade>` | sucht bekannte Programme und trägt sie ein |
| `AppDb CHECK` | listet fehlerhafte Einträge auf |

Alle Optionen, die Kategorien und die Liste der bekannten Programme beschreibt das Handbuch von AppDb.

### Desktop-Dateien

Jeder Eintrag des Startmenüs ist eine kleine Textdatei in `SYS:S/Applications` mit der Endung `.desktop`, nach dem Standard von freedesktop.org. Ändert sich eine, folgt das Startmenü sofort.

```
[Desktop Entry]
Type=Application
Name=Clock
Name[deutsch]=Uhr
Exec=SYS:Utilities/Clock
Categories=Utility;
```

Diese Schlüssel sind für BenchBar besonders nützlich:

| Schlüssel | Bedeutung |
|---|---|
| `NoDisplay` | `true`: nicht im Menü, aber für Fenster und Schnellstart bekannt |
| `StartupWMClass` | Name des Prozesses, der die Fenster öffnet, falls er nicht der des Programms ist; für das Icon auf dem Fensterknopf |
| `X-Amiga-WindowTitle` | AmigaDOS-Muster für die Titel der Fenster, wenn der Name nicht hilft |
| `X-Amiga-QuickLaunch` | `true`: im Schnellstart |
| `X-Amiga-QuickLaunchPosition` | Platz dort, ab 1; ohne Angabe hinten |

## ARexx

Der Port von BenchBar heißt `BENCHBAR`. Argumente mit Leerzeichen stehen in Anführungszeichen, die Zeichenketten von ARexx darum am besten in einfachen. `RC` ist 0 bei Erfolg, 5, wenn es das Genannte nicht gibt, und 10 bei anderen Fehlern.

| Befehl | Wirkung |
|---|---|
| `SYMBOL SET <Name> [IMAGE <Datei>] [HINT <Text>] [COMMAND <Befehl>]` | zeigt ein Symbol neben der Uhr oder ändert, was angegeben ist; ein Klick darauf führt den AmigaDOS-Befehl aus |
| `SYMBOL REMOVE <Name>` | entfernt das Symbol |
| `ATTENTION <Programm> [OFF]` | hebt alle Fenster eines Programms hervor oder beendet das |

Dateien und Programme brauchen den vollen Pfad. Das Programm für `ATTENTION` nennt man mit seiner Desktop-Datei ohne `.desktop`, seinem Namen im Startmenü oder seiner Programmdatei. Ein Symbol bleibt nach dem Ende des Skripts, bis es entfernt wird oder die Leiste endet.

```
/* eine Sicherung mit Symbol */
ADDRESS BENCHBAR
'SYMBOL SET "Backup" IMAGE "SYS:Utilities/Clock.info" HINT "Backup"'
ADDRESS COMMAND 'Copy Work: Backup: ALL QUIET'
'SYMBOL REMOVE "Backup"'
'ATTENTION Shell'
```

AppDb hat einen eigenen Port, `APPDB`. Damit listen Skripte die Programme auf und starten sie, siehe das [Handbuch von AppDb](AppDb.guide).

## Für Entwickler

BenchBar ist dafür gedacht, von anderen Programmen benutzt zu werden. Drei Dinge sind möglich, vom Einfachen zum Interessanten:

- das eigene Programm bei der Installation ins Startmenü eintragen,
- die Liste der startbaren Programme im eigenen Programm benutzen, etwa in einem Starter oder einem Dateimanager,
- ein Applet schreiben, oder das eigene Programm ein Symbol zeigen oder ein Fenster melden lassen, das Aufmerksamkeit braucht.

Diese Seiten geben einen Überblick. Alles ausführlich und mit vollständigen Beispielen steht in der Schublade [Developer](#die-schublade-developer) des Archivs.

### Das eigene Programm im Startmenü

Das Startmenü zeigt, was in `SYS:S/Applications` liegt. Am besten schreibt Ihr Installer die Desktop-Datei selbst, dann bestimmen Sie Name, Übersetzungen, Beschreibung und Kategorie. Es klappt auch, wenn BenchBar erst später installiert wird. Wo AppRun vorhanden ist, genügt eine Zeile:

```
AppRun REGISTER Work:MyProgram/MyProgram CATEGORY Graphics
```

Ein Beispiel für den Installer und alle Schlüssel stehen im [Handbuch von AppDb](AppDb.guide).

### AppDb in eigenen Programmen

AppDb gibt jedem Programm die sortierte Liste der startbaren Anwendungen, mit übersetzten Namen, Icons und Kategorien. Es startet sie, auf Wunsch mit Dateien, und meldet Änderungen. Ihr Programm übersetzt dafür die Datei `appdb_client.c` mit. Auch das beschreibt das [Handbuch von AppDb](AppDb.guide); BenchBar ist dafür nicht nötig.

### Eigene Applets

Ein Applet ist ein normales Programm, das über BenchBar ein Symbol zeigt. Es übersetzt `benchbar_client.c` mit:

```
struct TagItem tags[] = { { BAR_Pixels, (ULONG)pixels },
    { BAR_Hint, (ULONG)"Hello" }, { TAG_DONE, 0 } };
struct BarSymbol *symbol = bar_open("MyApplet", tags, NULL);
```

Danach wartet es auf `bar_signal()`, holt mit `bar_event()` Klicks und gewählte Menüpunkte ab und ändert mit `bar_set()` Bild, Hilfetext und Menü. Symbol und Menü zeichnet BenchBar im Aussehen des Themes.

Damit BenchBarPrefs es anbietet, ist zweierlei nötig: Das Programm liegt in der Schublade `Applets`, und sein Symbol heißt wie seine Datei. Ein vollständiges Applet mit rund 150 Zeilen ist `HelloApplet.c` in der Schublade Developer. Ein Fenster hervorheben kann jedes Programm mit einer einzigen Zeile:

```
bar_attention(window, TRUE);
```

Skripte erreichen das meiste davon über [ARexx](#arexx).

### Die Schublade Developer

Sie liegt im Archiv und wird nicht installiert. Ihre Dokumentation ist englisch.

| Datei | Inhalt |
|---|---|
| `BenchBar-Dev.guide` | Einführung: Desktop-Dateien und Installer, AppDb und Applets Schritt für Schritt |
| `DesktopEntries.guide` | das Format der Desktop-Dateien im Einzelnen |
| `BenchBar-API.guide` | Referenz aller Funktionen, Strukturen und ARexx-Befehle |
| `C/` | Header und die beiden Client-Module zum Mitübersetzen |
| `Examples/` | HelloApplet (ein kleines Applet), SymbolTest (alle Arten von Ereignissen), AppList (benutzt AppDb), Symbol.rexx |

Alles steht unter der MIT-Lizenz und darf in eigenen Programmen benutzt werden, auch in kommerziellen.

## Bekanntes Verhalten

- Wird der Workbench-Bildschirm geschlossen und wieder geöffnet, etwa nach dem Ändern des Bildschirmmodus, sind versteckte Fenster wieder sichtbar.
- Eine automatisch ausgeblendete Leiste kommt nicht hervor, während ein Icon gezogen wird.
- Läuft MagicMenu, fängt es die rechte Maustaste meistens ab. Die Menüs der rechten Maustaste öffnen sich dann nur, wenn Sie die Leiste vorher mit einem Linksklick aktiviert haben.
- Meldet das Startmenü „AppDb läuft nicht“, fehlt AppDb in `C:`, oder es wurde mit Exchange beendet.

## Autor und Lizenz

André Gewert, Elisenstraße 4, 23554 Lübeck

agewert@ubergeek.de, https://www.ubergeek.de

Wer sich bedanken oder mich unterstützen möchte, schickt mir bitte eine Postkarte an die genannte Adresse.

Der Code wurde weitgehend mit Claude Code (Anthropic) geschrieben. Konzept, Entscheidungen und Tests auf dem Amiga: André Gewert.

BenchBar steht unter der MIT-Lizenz, siehe die Datei `LICENSE`. Die Quellen liegen im Archiv und unter https://github.com/andregewert/Amiga-BenchBar.
