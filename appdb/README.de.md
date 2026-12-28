# AppDb

*[English version](README.md)*

AppDb weiß, welche Programme auf deinem Amiga installiert sind, und sagt es jedem Programm, das danach fragt. Für AmigaOS 3.2.

Jedes Dock, jedes Startmenü und jeder Starter auf dem Amiga hat seine eigene Liste von Programmen, und jede füllst du von Hand. Mit AppDb gibt es eine Liste für alle: eine Schublade mit einer kleinen Textdatei je Programm.

```
[Desktop Entry]
Type=Application
Name=PicoPaint
Comment=Paints and converts pictures
Comment[deutsch]=Malt und wandelt Bilder
Exec=Work:Graphics/PicoPaint/PicoPaint
Categories=Graphics;
```

Speichere das als `SYS:S/Applications/PicoPaint.desktop`, und das Programm steht in jedem Menü, das AppDb benutzt, in der richtigen Kategorie und in der Sprache des Benutzers. Lösche die Datei, und es ist wieder weg.

Das haben wir nicht erfunden: Es ist die [Desktop Entry Specification](https://specifications.freedesktop.org/desktop-entry/latest/) von freedesktop.org, die Linux-Desktops seit vielen Jahren benutzen, mit [einigen Abweichungen](docs/DesktopEntries.md) (englisch) für den Amiga.

## Was dazugehört

| Programm | Zweck |
|---|---|
| **AppDb** | ein kleines Commodity: liest die Dateien, bemerkt Änderungen und gibt die fertige Liste heraus |
| **AppDbEditor** | bearbeitet die Einträge in einem Fenster; neue entstehen durch Ablegen eines Piktogramms |
| **AppRun** | Shell-Befehl: listet und startet Programme, legt Einträge an und löscht sie |
| **AppScan** | Shell-Befehl: sucht in Schubladen und auf Laufwerken nach bekannten Programmen und trägt sie ein |

Einträge für die Programme von AmigaOS 3.2 liegen bei. Alle Programme sprechen Deutsch und Englisch.

## Für Anwender

```
AppScan Work: LIST
AppScan Work:
AppRun PicoPaint
AppRun REGISTER Work:Tools/MyTool CATEGORY Utility
```

Die erste Zeile zeigt, welche bekannten Programme auf `Work:` liegen, die zweite trägt sie ein. Die dritte startet ein Programm, egal wo es installiert ist. Die letzte trägt ein Programm ein, das nicht bekannt ist.

Was sich daraus machen lässt, zeigt [BenchBar](https://github.com/andregewert/Amiga-BenchBar), eine Taskleiste mit Startmenü.

## Für Autoren von Programmen

Eine Datei, geschrieben von deinem Installer, und dein Programm erscheint in allen Menüs. Wem eine einzige Zeile lieber ist, für den legt AppRun die Datei an:

```
AppRun REGISTER "Work:Graphics/PicoPaint/PicoPaint" CATEGORY Graphics
```

Das Format beschreibt [Desktop entries on AmigaOS](docs/DesktopEntries.md) (englisch). Die Dateien nützen auch ohne AppDb: Sie sind einfacher Text an einem bekannten Ort, und jeder darf sie lesen.

## Für Autoren von Startern, Docks und Menüs

Du schreibst die Oberfläche, AppDb erledigt den Rest: Dateien auswerten, übersetzen, sortieren, die Schublade überwachen und Programme starten, wie von der Workbench oder aus der Shell, auf Wunsch mit Dateien.

```
const AppList *apps = appdb_get(0);

if (apps) {
    ULONG i;

    for (i = 0; i < apps->count; i++)
        Printf("%s: %s\n", (LONG)apps->entry[i]->category, (LONG)apps->entry[i]->name);
    appdb_release(apps);
}
appdb_launch("PicoPaint");
```

- Eine C-Datei wird mit übersetzt, `client/appdb_client.c`; eine Library muss nicht installiert werden.
- Alle Programme teilen sich eine Liste im Speicher. Sie ändert sich nie, während du sie benutzt; ein Signal meldet, wenn es eine neue gibt.
- Heute übersetzte Programme laufen mit jedem späteren AppDb: Die Schnittstelle wächst nur.

Skripte benutzen den ARexx-Port:

```
/* alle Spiele */
ADDRESS APPDB
LIST apps.
DO i = 0 TO apps.COUNT - 1
   IF apps.i.CATEGORY = 'Game' THEN SAY apps.i.NAME
END
```

Die Funktionen sind in `include/appdb.h` beschrieben, die Liste in `include/applist.h`, die Befehle für ARexx in `include/appdb_rexx.h`. `client/example/AppList.c` ist ein vollständiges Beispiel.

## Installation

Vorausgesetzt wird AmigaOS 3.2. Zurzeit ist AppDb Teil des Archivs von [BenchBar](https://github.com/andregewert/Amiga-BenchBar), das es auch installiert. Ein eigenes Paket folgt.

## Bauen

Braucht bebbos amiga-gcc und das NDK 3.2 unter `/opt/amiga` sowie Python 3; für die Dokumentation Doxygen.

```
git submodule update --init
make          # bin/
make check    # Host-Tests
make guide    # das Format als AmigaGuide
make docs     # die Quellen als HTML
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
