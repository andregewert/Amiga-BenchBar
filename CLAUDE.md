# BenchBar – Hinweise für Claude

Taskleiste nach dem Vorbild von Windows 95/98 für die Workbench von AmigaOS 3.2, cross-kompiliert
mit bebbos amiga-gcc. Kein ReAction, kein GadTools: ein randloses Intuition-Fenster, in das direkt
gezeichnet wird. Dazu das eigenständige Commodity **AppDb** (`appdb/`), die Datenbank der
installierten Programme (`.desktop`-Dateien). Überblick in `docs/guide/BenchBar.de.md`.

Gemeinsame Regeln aller Amiga-Projekte kommen aus dem Submodule `amiga-devkit`:

@amiga-devkit/docs/Amiga-Regeln.md

Regeln für Dokumentationskommentare (Doxygen, `make docs`):

@amiga-devkit/docs/Dokumentation.md

## Aufbau

| Datei | Inhalt |
|---|---|
| `src/winlist.c/.h` | portabel: Fenster der Leiste in stabiler Reihenfolge, Abgleich mit Schnappschüssen |
| `src/groups.c/.h` | portabel: welche Fenster sich einen Knopf teilen. Fenster eines Knopfs stehen in der Fensterliste nebeneinander (`regroup()` in `main.c`); Nummern aus `bar_hit()` sind Knöpfe, keine Plätze in der Liste. Beim zusammengefassten Schnellstart (`QUICK_MERGED`) gibt es Knöpfe ohne Fenster: vor `groups.first[k]` immer `groups.size[k]` prüfen |
| `src/badge.c/.h` | portabel: Bild der Zahl auf dem Knopf einer Gruppe (eigene Ziffern, Form, Rahmen, Stil) für `draw_badge()` in `draw.c` |
| `src/layout.c/.h` | portabel: Geometrie der Knöpfe, Treffertest |
| `src/windows.c/.h` | Schnappschuss der Fenster des Screens, Verstecken/Zeigen/Aktivieren; im Header steht, was über `HideWindow()` und `ShowWindow()` in V47 bekannt ist |
| `src/draw.c/.h` | gesamtes Aussehen von Leiste (über eine Bitmap) und Menü (direkt ins Fenster) |
| `src/startmenu.c/.h` | portabel: Kategorien, Programme je Kategorie, Suche, Blättern in langen Menüs |
| `src/recent.c/.h`, `src/recentfile.c/.h` | zuletzt benutzte Programme: Liste (portabel) und ihre Datei `ENVARC:BenchBar/Recent` |
| `src/menu.c/.h` | Popup-Fenster des Startmenüs, Maus und Tasten, Suchansicht |
| `src/context.c/.h` | Kontextmenü (Rechtsklick) und Liste der Fenster eines Knopfs; Befehle und Bedeutung in `src/main.c` |
| `src/clock.c/.h` | Text der Uhr nach den Formaten der Locale; geprüft in `update()` |
| `src/calendar.c/.h` | portabel: Kalenderrechnung (Tage wie in `struct DateStamp`) |
| `src/calwin.c/.h` | Kalenderfenster über der Uhr; Namen und erster Wochentag aus `clock.c` |
| `src/switcher.c/.h`, `src/switchwin.c/.h` | Fensterwechsler mit großen Icons: Geometrie (portabel) und Fenster; zeichnet nur, was sich geändert hat (`switchwin_update()` in `redraw()`). Ablauf in `window_key()`, `switch_tick()` und `switch_now()` in `main.c`: Die Einstellung `Switcher` entscheidet allein, ob das Fenster erscheint, nie die Dauer des Drucks (Wunsch des Benutzers). Ob die Taste noch gehalten wird, weiß `commodity_held()` |
| `src/tip.c/.h` | Hilfetext über der Leiste; `update_tip()` in `main.c` fragt die Mausposition ab, da nur das aktive Fenster Mausbewegungen bekommt |
| `common/datetext.c/.h` | Datum und Uhrzeit als Text über `FormatDate()` |
| `common/timeformat.c/.h` | portabel: Zeitformat der Locale ohne Sekunden |
| `src/system.c/.h` | Dialog „Befehl ausführen“ über den ARexx-Port der Workbench, Neustart |
| `src/popup.c/.h` | Gemeinsames der Menüfenster: Öffnen, Nachrichten, Tastencodes |
| `src/image.c/.h` | portabel: ARGB-Bilder in ein Quadrat einpassen, mischen |
| `src/motifs.c/.h` | portabel: eingebaute Icons (Startknopf, Fenster ohne Icon, Kategorien, feste Einträge) als Textbilder, jedes in 16, 24 und 32 Pixeln; Vorschau mit `make motifs` |
| `src/icons.c/.h` | Icons der Programme: lesen (icon.library, Datatypes), an den Screen anpassen, zeichnen; auch für laufende Programme, die AppDb nicht kennt (`icons_program()`, Datei aus `windows_program_file()`, dort steht, wie sie ohne Risiko erfragt wird) |
| `src/appmatch.c/.h` | portabel: Zuordnung Fenster → Programm (Reihenfolge der Regeln im Header) |
| `src/settings.c/.h` | portabel: Einstellungen, ihre Vorgaben und das Textformat |
| `src/prefsfile.c/.h` | Einstellungsdatei in `ENV:` lesen und überwachen |
| `src/theme.c/.h` | portabel: Theme-Datei lesen, Fehlendes ergänzen (Reihenfolge der Elemente und Vererbung im Header) |
| `src/themefile.c/.h` | Theme-Datei lesen und überwachen |
| `src/themepath.c/.h` | Theme-Datei finden (Schublade `Themes` neben dem Programm, dann `ENVARC:`), auch für BenchBarPrefs |
| `src/pattern.c/.h` | Hintergrundmuster: Bild über Datatypes laden und kacheln |
| `src/backdrop.c/.h` | durchscheinende Menüs: Bildschirminhalt vor dem Öffnen aufnehmen und mischen; warum er nach dem Schließen kurz aufgehoben wird, steht im Header. Menüfenster darum nur mit `popup_open()`/`popup_close()` |
| `src/tint.c/.h` | durchscheinende Farbe über ein Bild legen; `make_tints()` in `draw.c` bereitet die Flächen der Leiste vor, damit nicht bei jedem Zeichnen gemischt wird |
| `themes/Patterns/` | Bilder dazu, erzeugt von `tools/patterns.py` (`make patterns`) |
| `themes/*.theme` | mitgelieferte Themes; `Example.theme` beschreibt alle Schlüssel und entspricht dem Aussehen ohne Theme (Host-Test) |
| `src/commodity.c/.h` | Commodity: Exchange, Rechtsklick auf die (nicht aktive) Leiste, Tasten für Startmenü und Fensterwechsel |
| `prefs/main.c` | Voreinsteller `BenchBarPrefs`: ReAction-Fenster, eigener Katalog in `prefs/catalogs/` |
| `prefs/about.c/.h` | Seite „Über“ von BenchBarPrefs (Zeichenhook von `space.gadget`), Aussehen wie in TinyDev |
| `prefs/save.c/.h` | Einstellungsdatei schreiben (`ENV:`, `ENVARC:`), Kommentare darin bleiben erhalten |
| `tools/icons.py`, `tools/mkdist.py` | Motive der Programm-Icons (`make icons`), Aminet-Archiv (`make dist`) |
| `docs/guide/BenchBar.en.md`, `BenchBar.de.md` | Handbuch für Anwender. `amiga-devkit/tools/mkguide.py` macht daraus eine AmigaGuide-Datei mit Sprachwahl (`bin/BenchBar.guide`, bei `make`); im Kopf des Skripts, welches Markdown es versteht |
| `docs/guide/Developer.md` | Einführung für Entwickler (nur englisch), im Archiv `Developer/BenchBar-Dev.guide`; daneben die Referenz `BenchBar-API.guide` aus den Headern (beide mit `make guide`) |
| `tools/preview.py`, `tools/preview/` | Bilder für die READMEs (`docs/*.png`): zeichnet alle Themes mit dem echten `src/draw.c` auf dem Host. `make preview ADF=<Schublade ADF der CD von AmigaOS 3.2>` |
| `package/` | Aminet-Readme und Installer (ISO-8859-1); im Kopf von `Install` die zwei Arten der Installation (im System verteilt, eine Schublade), `Startup` ist das Projekt für `WBStartup` dazu |
| `appdb/Makefile`, `appdb/common/` | AppDb baut für sich allein (`make`, `make check`, `make docs`, `make guide` in `appdb/`); das Makefile von BenchBar ruft es auf (`APPDB`). `appdb/common/locale.c` ist eine eigene Kopie, Fehler darin in beiden beheben |
| `common/locale.c/.h` | Kataloge, `S()`; je Programm einmal übersetzt (`CATALOG_NAME`, eigenes `messages.h`) |
| `appdb/include/` | öffentliche Schnittstelle: `applist.h` (Daten, portabel), `appdb.h` (Funktionen und Protokoll) |
| `appdb/docs/DesktopEntries.md` | Beschreibung des Formats der Desktop-Dateien (englisch), unabhängig von AppDb und BenchBar; im Archiv `Developer/DesktopEntries.guide`. Ändert sich der Parser oder die Art des Starts, auch hier |
| `appdb/client/appdb_client.c` | Client-Modul zum Einbinden in andere Programme |
| `appdb/src/desktop.c/.h` | portabel: Parser der Desktop-Dateien, `Exec` → AmigaDOS-Befehlszeile |
| `appdb/src/packlist.c/.h` | portabel: Liste sortieren und in einen Speicherblock packen |
| `appdb/src/scan.c`, `launch.c`, `main.c` | Verzeichnis lesen, Programme starten (eigener Prozess), Commodity |
| `appdb/src/rexx.c/.h` | ARexx-Port `APPDB`, Befehle in `appdb_rexx.h` |
| `appdb/src/deskfile.c/.h` | portabel: einzelne Schlüssel einer Desktop-Datei ändern, alles andere darin bleibt (auch im Editor) |
| `appdb/src/deskio.c/.h` | Desktop-Datei als Text lesen und sicher schreiben (auch im Editor) |
| `appdb/src/deskprog.c/.h` | Programme, für die Desktop-Dateien entstehen: Art der Datei, vorhandener Eintrag, neuer Dateiname, Schreiben, Schublade (Editor, AppRun und AppScan) |
| `appdb/src/quick.c/.h` | Schnellstart ändern (`appdb_quick()`): schreibt die Plätze in die Desktop-Dateien |
| `appdb/editor/entries.c`, `editwin.c`, `search.c`, `drops.c`, `ui.c`, `main.c` | Programm `AppDbEditor` (ReAction): Liste der Dateien, Dialog, Suche nach Programmen, abgelegte Icons (AppWindow), Gadgets, Hauptfenster; eigener Katalog |
| `appdb/shell/main.c`, `lookup.c/.h` | Shell-Befehl `AppRun`: Programme auflisten und starten, Einträge anlegen und löschen (`REGISTER`, `UNREGISTER`, ohne AppDb); Suche nach Name und Kategorie (portabel); eigener Katalog |
| `appdb/src/progscan.c/.h` | Suche nach bekannten Programmen für AppScan und den Editor (Reihenfolge und Listen im Header) |
| `appdb/src/known.c/.h` | portabel: Zeilen der Liste `KnownPrograms` (Format im Header); der Host-Test prüft auch die mitgelieferte Liste |
| `appdb/appscan/main.c`, `KnownPrograms` | Shell-Befehl `AppScan`: trägt gefundene Programme ein; mitgelieferte Liste; eigener Katalog |
| `appdb/examples/*.desktop` | Standardumfang: Programme von AmigaOS 3.2 mit eigenem Icon und Fenster, ohne Commodities; Vorgaben für den Schnellstart. `make` kopiert sie nach `bin/Applications/` |
| `api/benchbar.h`, `api/benchbar_client.c` | öffentliche Schnittstelle der Leiste für andere Programme (Symbole neben der Uhr, Fenster melden) mit Protokoll; Client-Modul zum Einbinden |
| `api/benchbar_rexx.h`, `appdb/include/appdb_rexx.h` | Befehle der ARexx-Ports (nur Beschreibung und Portname) |
| `api/example/HelloApplet.c`, `appdb/client/example/AppList.c` | kleinstes vollständiges Applet und Beispiel für `appdb.h`, erklärt in `docs/guide/Developer.md`; auch als Programme in `Developer/Examples` |
| `api/example/SymbolTest.c` | Beispiel und Testprogramm dazu (Shell, englisch, ohne Katalog), nach `bin/Applets/` und im Archiv nach `Developer/Examples`; ebenso `Symbol.rexx` für den ARexx-Port |
| `applets/common/applet.c/.h` | Gerüst aller Applets: Start, Optionen, Symbol, Menü (auch eigene Einträge), Zeitgeber, eigene Signale, Klick; das Applet beschreibt sich in `struct AppletProgram`; `colour.c` portabel (Farben in Optionen), `label.c` portabel (Anfang eines Textes in einer Zeile) |
| `applets/clocks/` | Applets `PolarClock` und `BinaryClock` aus denselben Quellen (`main.c` je Uhr einmal übersetzt), gemeinsamer Katalog `BenchBar-Clocks`; `faces.c` portabel (Bilder) |
| `applets/sysmeter/` | Applet `SysMeter`: CPU-Last und Speicher; `meter.c` portabel (Bild, Text), `cpuload.c` misst mit Stichproben in einem Software-Interrupt (Verfahren und Annahme über exec im Header). `test/CpuTest.c` prüft das auf dem Amiga (`bin/CpuTest`, nicht im Archiv) |
| `applets/netstatus/` | Applet `NetStatus`: Symbol für den Zustand des Netzwerks; `netinfo.c`, `netpics.c` portabel (Antwort des Stacks auswerten, Bilder), `query.c` fragt den Stack, ohne ihn zu starten; eigener Katalog |
| `applets/cliphistory/` | Applet `ClipHistory`: zuletzt kopierte Texte; `clips.c`, `clippic.c` portabel (Liste, IFF FTXT, Beschriftung; Bild), `clipdev.c` überwacht clipboard.device mit einem Hook (im Header, warum angekündigte Texte ausgelassen werden); Texte nie auf die Platte schreiben; eigener Katalog |
| `applets/notes/` | Applet `Notes`: Notizzettel mit eigenem ReAction-Fenster (`notewin.c`, Klassen nur bei offenem Fenster geöffnet); `notefile.c` schreibt sicher (neue Datei, dann umbenennen); `notes.c`, `notepic.c` portabel (Fensterposition, Textende, Bild); eigener Katalog |
| `applets/screenshot/` | Applet `Screenshot`: Bilder der Workbench als IFF ILBM; `ilbm.c`, `shots.c`, `campic.c` portabel (Encoder, Dateinamen und Bereich, Bild), `grab.c` kopiert die Bitmap des Screens an den Layern vorbei und speichert, `area.c` zeigt die Kopie bildschirmfüllend zum Aufziehen eines Rahmens (die Leiste bleibt dann hinten, siehe `windows_snapshot()`); eigener Katalog |
| `src/tray.c/.h` | portabel: Symbole neben der Uhr, ihre Reihenfolge und Ereignisse |
| `src/applets.c/.h` | portabel: Einstellung `Applets` (welche die Leiste startet, ihre Reihenfolge); im Header die Schubladen und wie ein Applet endet. Gestartet und beendet in `update_applets()` in `main.c` |
| `prefs/finder.c/.h` | sucht die vorhandenen Applets |
| `src/server.c/.h` | Port der Schnittstelle: Nachrichten beantworten, Programme erkennen, die ohne Abmeldung geendet haben |
| `src/rexx.c/.h` | ARexx-Port `BENCHBAR` der Leiste, Befehle in `api/benchbar_rexx.h`; Symbole von Skripten haben keine Task (`client == NULL`) |
| `src/drops.c/.h` | Icons der Workbench auf der Leiste ablegen (AppWindow, Zonen); im Header, was die Workbench während des Ziehens sperrt. Ausgewertet in `handle_drops()` in `main.c`, Start mit Dateien über `appdb_open()` |
| `src/wbnotify.c/.h` | Schließen/Öffnen der Workbench über `screennotify.library` (optional); Reihenfolge von Schließen, Öffnen und Antworten im Header, sonst Deadlock |
| `src/main.c` | Start, zweiter Start beendet, Fenster, Timer-Abfrage, Mausklicks |
| `test/hosttest.c`, `appdb/test/*.c` | Host-Tests (ASan/UBSan) der portablen Module |

## Regeln

- `winlist.c`, `groups.c`, `badge.c`, `layout.c`, `startmenu.c`, `image.c`, `appmatch.c`, `settings.c`, `timeformat.c`, `calendar.c`, `recent.c`, `motifs.c`, `tray.c`, `applets.c`, `theme.c`, `switcher.c`, `desktop.c`, `packlist.c`, `deskfile.c`, `lookup.c`, `known.c`, `netinfo.c`, `netpics.c`, `faces.c`, `colour.c`, `clips.c`, `clippic.c`, `notes.c`, `notepic.c`, `label.c`, `ilbm.c`, `shots.c`, `campic.c` und `meter.c` bleiben reines ANSI-C ohne Amiga-Header.
- Fremde Fenster können jederzeit verschwinden: Zeiger auf sie nur unter `LockIBase()` lesen und vor
  jedem Aufruf unter `Forbid()` prüfen (`find_window()`). Unter `LockIBase()` keine
  Intuition- oder Layers-Funktionen aufrufen.
- Keine Intuition-Funktionen patchen (Entscheidung des Benutzers). Nur der Workbench-Screen.
- ScreenNotify liegt unter `~/AmiLib/ScreenNotify10`. Seine Lizenz verbietet, Dateien daraus in andere
  Pakete zu übernehmen: weder Header noch Library ins Repository oder Archiv kopieren.
- Die Leiste mit ihren Menüs zeichnet alles selbst und nie mit einem UI-Toolkit (ReAction, GadTools): Nur so
  können Themes ihr Aussehen frei bestimmen (Vorgabe des Benutzers). Eigenständige Programme mit eigenem Fenster
  (`prefs/`, `appdb/editor/`, Applets) dürfen ReAction benutzen; ein Applet öffnet sein Fenster selbst, nie die Leiste.
- BenchBarPrefs und Leiste kennen nur die
  gemeinsame Datei. Abweichend vom Styleguide: keine Tooltypes; fünf Karteireiter statt einer Kategorienliste
  (Aussehen: das Theme und alles, was es vorschlagen darf; Leiste; Startmenü; Applets; Über). Einige Einstellungen darf das Theme vorschlagen (`settings_merge()`): In `main.c` ist `chosen` die
  Datei des Benutzers, `settings` das zusammengeführte Ergebnis; nur dieses benutzen. Eine neue Einstellung: `src/settings.c/.h` mit Host-Test, Gadget in `prefs/main.c`, Handbuch.
- Die Leiste wartet nie auf ein fremdes Programm und schickt ihm nichts von sich aus, sie beantwortet nur
  dessen Nachrichten. Eine liegende Nachricht nur nach `alive()` anfassen (`server.c`).
- `UtilityBase` nie selbst definieren (Ausnahme von der Regel „Basen mit `= NULL`“): libnix multipliziert und
  dividiert auf dem 68000 über die utility.library und öffnet sie im Startcode. Eine eigene Basis verdeckt
  das, und das Programm stürzt bei der ersten Multiplikation ab.
- `filter_input()` in `commodity.c` läuft in der Task von input.device: kein DOS, kein Warten.
- Aussehen nur in `draw.c`. Die Bitmap hat keinen Layer, also kein Clipping. Stifte, Rahmen, Textstil und
  Abstände immer über das Element des Themes (`c->pen[EL_...]`), nie direkt aus `dri_Pens`. Ohne Theme muss
  das Aussehen gleich bleiben.
- Alles, was ein Programm sucht (andere Programme, Applets, Themes, Kataloge), zuerst in seiner eigenen Schublade
  suchen: BenchBar läuft auch aus dem Archiv und bei Installation in eine Schublade.
- Neuer Schlüssel im Theme: `src/theme.c/.h` mit Host-Test und `themes/Example.theme`.
- Kein sichtbarer Text fest im Code: `catalogs/BenchBar.cd` bzw. `appdb/catalogs/AppDb.cd` `appdb/editor/catalogs/AppDbEditor.cd` `appdb/shell/catalogs/AppRun.cd` `appdb/appscan/catalogs/AppScan.cd` `applets/clocks/catalogs/BenchBar-Clocks.cd`, `applets/sysmeter/catalogs/BenchBar-SysMeter.cd`, `applets/cliphistory/catalogs/BenchBar-ClipHistory.cd`, `applets/notes/catalogs/BenchBar-Notes.cd`, `applets/screenshot/catalogs/BenchBar-Screenshot.cd` und `applets/netstatus/catalogs/BenchBar-NetStatus.cd`, dazu die
  `.ct`-Dateien; `messages.h` wird erzeugt. Die Kategorien (`MSG_CAT_...`) stehen in der Reihenfolge
  von `enum MenuCategory`, im Editor in der von `enum MainCategory` (beide gleich halten). Gezeigt
  werden sie nach ihrer Übersetzung sortiert.
- Namen, die der Anwender sieht, mit `natsort.h` aus dem Devkit sortieren, nicht mit eigenen Vergleichen.
- Applets (`applets/`) benutzen von der Leiste nur `api/`, nichts aus `src/`. Ihr Symbol heißt wie ihre Datei, die
  in `bin/Applets/` landet; ein neues auch in `APPLETS` und seinen Katalog in `CATALOGS` in `tools/mkdist.py` eintragen. Kataloge der Applets heißen `BenchBar-<Name>.catalog`, weil sie in das Verzeichnis des Systems kommen; mit Endung höchstens 30 Zeichen (Grenze von FFS). Sie starten wie aus der Shell und lesen trotzdem ihre Tooltypes.
- Für Anwender sichtbare Änderungen stehen im Handbuch, immer in beiden Sprachen und mit derselben Struktur (`make` prüft
  Struktur und Verweise); bei Applets Hilfetext, Klick, Menü und Tooltypes. Die READMEs und die Aminet-Readme bleiben kurz: nur das
  Wesentliche, keine Optionen und Tabellen. Schnittstellen und Regeln für Applets auch in `docs/guide/Developer.md`.
- Nach sichtbaren Änderungen an Zeichencode oder Themes `make preview` ausführen und die Bilder ansehen.
- Neue öffentliche Header in `DEVHEADERS` (Makefile, für `make guide` → `BenchBar-API.guide`) und `DEVELOPER`
  (`tools/mkdist.py`, Schublade `Developer` des Archivs) eintragen; ihre Kommentare lesen Anwender der Schnittstelle.
- AppDb hängt nicht von BenchBar ab und soll in ein eigenes Repository, sobald die Schnittstelle
  stabil ist: nichts von außerhalb in `appdb/` einbinden
  (nur das Devkit). BenchBar benutzt davon nur `appdb/include/` und `appdb/client/`.
- Eine `AppList` wird nie geändert, nur durch eine neue ersetzt; Zähler der Benutzer im Block davor.
- Schnittstelle von AppDb (`appdb/include/`): Übersetzte Programme müssen mit jedem späteren AppDb laufen. Felder und
  Befehle nie entfernen, verschieben oder umdeuten, neue nur am Ende von `AppEntry`, `AppList`, `AppDbMessage` und
  `enum AppDbCommand`; dabei `APPDB_VERSION` erhöhen und im Kommentar nennen, seit welcher Version es sie gibt.
- Icons nie beim Zeichnen lesen: `icons_draw()` merkt sie nur vor, `icons_load()` liest eines je Durchlauf
  der Ereignisschleife. Sie halten Stifte des Screens: vor dessen Schließen `icons_screen(NULL)`.
