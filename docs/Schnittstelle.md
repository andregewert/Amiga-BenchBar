# Schnittstelle der Leiste: was noch fehlt

Stand: 26.12.2026. Symbole neben der Uhr und Meldungen für Fenster sind umgesetzt; verbindlich beschrieben sind sie in
`api/benchbar.h`. Diese Datei hält den Entwurf für den Rest fest und entfällt, wenn alles fertig ist.

Entschieden: Bilder als Bildpunkte und als Datei, die Leiste zeichnet das Kontextmenü, ARexx kommt
als letzter Schritt, `NetStatus` liegt zunächst in diesem Repository.

## Reihenfolge

1. NetStatus
2. ARexx

## ARexx

Ein Port `BENCHBAR` für Skripte. Ein Skript bleibt nicht im Speicher und kann keine Klicks
empfangen, deshalb nennt es stattdessen einen Befehl.

| Befehl | Wirkung |
|---|---|
| `SYMBOL SET <Name> IMAGE <Datei> HINT <Text> COMMAND <Befehl>` | Symbol zeigen oder ändern; ein Klick führt den AmigaDOS-Befehl aus |
| `SYMBOL REMOVE <Name>` | Symbol entfernen |
| `ATTENTION <Programm>` | alle Fenster des Programms melden |

Rückgabecodes wie bei AppDb: 0, 5 (gibt es nicht), 10 (Fehler).

## Probe: Netzwerkstatus

Ein eigenes kleines Programm `NetStatus`, das den Entwurf auf die Probe stellt:

```
Symbol anmelden (Bild "getrennt"); geht das nicht, in 5 s neu versuchen
Schleife: Wait(Symbol | Timer | Ctrl-C)
  Timer, alle 5 s:  Zustand abfragen; nur bei Aenderung bar_set(Bild, Hilfetext)
  Klick:            Voreinsteller oder Statusfenster des TCP/IP-Stacks oeffnen
  Menue:            "Neu abfragen", "Beenden"
  GONE, Leiste weg: in 5 s neu anmelden;  GONE, vom Anwender entfernt: Programm beenden
Ende: bar_close()
```

Alles davon lässt sich mit den Funktionen aus `api/benchbar.h` ausdrücken. Die Abfrage selbst:

- `bsdsocket.library` öffnen; geht das nicht, läuft kein Stack.
- `IoctlSocket()` mit `SIOCGIFCONF` und `SIOCGIFFLAGS` nennt die Schnittstellen, ihre Adressen und ob
  sie aktiv sind. Das stammt aus BSD, die Konstanten stehen im NDK.
- `QueryInterfaceTagList()` liefert mehr, ist aber eine Erweiterung, die nicht jeder Stack hat.
- **Zu prüfen:** ob die Stacks sich beim `ioctl` einig sind und ob das Öffnen der Library bei einem
  von ihnen den Stack startet. Gezeigt wird auf jeden Fall nur „Schnittstelle aktiv“, nicht, ob das
  Internet erreichbar ist.
