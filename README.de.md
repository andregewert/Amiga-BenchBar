# BenchBar

*[English version](README.md)*

BenchBar ist eine Taskleiste mit Startmenü für die Workbench von AmigaOS 3.2.

![BenchBar mit dem Theme Classic95](docs/preview.png)

- Je Fenster ein Knopf; Fenster lassen sich verstecken, gruppieren und mit einer Taste wechseln
- Startmenü mit Suche, Schnellstart, Uhr mit Kalender
- Applets neben der Uhr: Netzwerk, CPU und Speicher, Verlauf der Zwischenablage, Notizen, Bildschirmfotos, zwei weitere Uhren
- Die Einträge des Startmenüs sind Desktop-Dateien nach der [Desktop Entry Specification](https://specifications.freedesktop.org/desktop-entry/latest/) von freedesktop.org, wie unter Linux, mit [einigen Abweichungen](https://github.com/andregewert/Amiga-AppDb/blob/main/docs/DesktopEntries.md) (englisch) für den Amiga
- Gelesen werden sie von **AppDb**, einem eigenständigen Commodity, das auch andere Programme benutzen können; Editor und Shell-Befehle liegen bei
- Schnittstellen für eigene Programme, Applets und ARexx-Skripte
- Stark konfigurierbar und damit für schwache Amigas ebenso gedacht wie für High-End-Systeme (PiStorm): Was Zeit oder Speicher kostet, lässt sich abschalten
- Keine Patches am System; native und RTG-Bildschirme, ab 4 Farben; Deutsch und Englisch

Vierzehn Themes liegen bei, eigene sind einfache Textdateien. Sechs davon ([die übrigen](docs/themes-more.png)):

![Sechs der Themes](docs/themes.png)

*Die Bilder sind eine Vorschau.*

## Voraussetzungen und Installation

- AmigaOS 3.2
- empfohlen: `screennotify.library` von Stefan Becker (Aminet, *ScreenNotify*)

Das Skript `Install` im Archiv starten.

## Dokumentation

Das Handbuch ist `BenchBar.guide` im Archiv, deutsch und englisch. Es lässt sich auch hier lesen: [deutsch](docs/guide/BenchBar.de.md), [englisch](docs/guide/BenchBar.en.md).

Für Programmierer: [BenchBar for developers](docs/guide/Developer.md) (englisch) erklärt Desktop-Dateien, AppDb und Applets mit Beispielen. Zusammen mit einer Referenz, den Headern und den Client-Modulen liegt es in der Schublade `Developer` des Archivs.

## Bauen

Braucht bebbos amiga-gcc und das NDK 3.2 unter `/opt/amiga` sowie Python 3; für das Archiv auch Doxygen und `lha`.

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
