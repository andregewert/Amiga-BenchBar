# Schnittstelle der Leiste: was noch fehlt

Stand: 26.12.2026. Symbole neben der Uhr, Meldungen für Fenster und das Programm `NetStatus`
(`tray/netstatus/`) sind umgesetzt; verbindlich beschrieben ist die Schnittstelle in `api/benchbar.h`.
Diese Datei hält den Entwurf für den Rest fest und entfällt, wenn alles fertig ist.

Entschieden: Bilder als Bildpunkte und als Datei, die Leiste zeichnet das Kontextmenü, ARexx kommt
als letzter Schritt.

## ARexx

Ein Port `BENCHBAR` für Skripte. Ein Skript bleibt nicht im Speicher und kann keine Klicks
empfangen, deshalb nennt es stattdessen einen Befehl.

| Befehl | Wirkung |
|---|---|
| `SYMBOL SET <Name> IMAGE <Datei> HINT <Text> COMMAND <Befehl>` | Symbol zeigen oder ändern; ein Klick führt den AmigaDOS-Befehl aus |
| `SYMBOL REMOVE <Name>` | Symbol entfernen |
| `ATTENTION <Programm>` | alle Fenster des Programms melden |

Rückgabecodes wie bei AppDb: 0, 5 (gibt es nicht), 10 (Fehler).
