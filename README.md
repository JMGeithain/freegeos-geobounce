# GeoBounce für FreeGEOS

Der rote Ball springt durch Ziegelwelten – nach dem Vorbild von **„Bounce“**
auf den Nokia-Handys und dem Nokia Communicator. Alle Ringe durchspringen,
dann öffnet sich der Ausgang. Dornen und Stachelkugeln kosten einen Ball,
Kristalle merken sich die Stelle, an der es weitergeht.

![Level 1](bilder/level1.png) ![Level 5](bilder/level5.png)

## Installation

`fertig/geobounc.geo` (oder `geobouncec.geo`, die Fehlerprüf-Version) in den
Ordner `WORLD` der FreeGEOS-Installation kopieren und im GeoManager
„GeoBounce“ starten.

## Steuerung

| Taste | Wirkung |
|---|---|
| ← → (oder A/D, 4/6) | rollen |
| ↑, Leertaste (oder W, 8) | springen – gedrückt halten = weiterhüpfen |
| P, Esc | Pause |
| Eingabe / Leertaste | im Kasten: weiter |
| F2 | neues Spiel |
| F1 | Hilfe |

Ein Mausklick ins Spielfeld startet oder setzt fort.

## Spielelemente

| | |
|---|---|
| Ziegel | Wände und Böden |
| Ring (gold) | einsammeln, wird grau – 500 Punkte |
| Ausgang | vergittert, bis alle Ringe da sind – 5000 Punkte |
| Dornen | oben, unten, seitlich – kosten einen Ball |
| Stachelkugel | wandert waagerecht oder senkrecht hin und her |
| Kristall | Rückkehrpunkt, leuchtet gelb – 500 Punkte |
| Extraball | ein Ball mehr (höchstens 9) – 1000 Punkte |
| Sprungfeder | wirft den Ball gut 5 Ziegel hoch |

## Level

1. Erste Schritte · 2. Treppauf · 3. Dornengarten · 4. Federhaus ·
5. Stachelkugeln · 6. Tunnelgänge · 7. Hoch hinaus (scrollt auch senkrecht) · 8. Finale

Erreichte Level werden in der GEOS.INI gemerkt (`[GeoBounce] Level`) und sind
dann unter *Spiel → Level wählen* freigeschaltet. Dort stehen auch Rekord,
Ton und Farbwahl.

![Level 7 in 16 Farben](bilder/level7-16farben.png)

## Menüs

* **Datei** – Info über GeoBounce (mit Logo wie bei Rechner und Metronom)
* **Spiel** – Neues Spiel, Level von vorn, Pause, Level wählen
* **Optionen** – Ton an/aus, 16 Farben / Echtfarben (RGB); bei 16-Farben-Treibern wird automatisch „16 Farben“ gewählt

## Aufbau

| Datei | Inhalt |
|---|---|
| `GeoBounc/geobounc.goc` | Oberfläche, Zeichnen, Ablauf, Klänge |
| `GeoBounc/blogic.h` | Spiellogik in reinem C (Physik, Kollision, Ringe …) |
| `GeoBounc/blevels.goh` | Level – erzeugt aus `tools/levels.txt` |
| `GeoBounc/bicon.goh` | Programmsymbol – erzeugt mit `tools/make_icon.py` |
| `GeoBounc/blogo.goh` | Logo im Info-Fenster |
| `test/solve.c` | Prüfstand: Breitensuche mit der echten Physik, ob jedes Level schaffbar ist |

Das Spielfeld ist eine VisClass so groß wie die größte Welt (128 × 24 Ziegel);
die GenView zeigt 480 × 288 Punkte davon und scrollt per
`MSG_GEN_VIEW_SET_ORIGIN` mit. GEOS schiebt das Bild selbst und lässt nur den
frei gewordenen Streifen neu zeichnen; pro Tick werden nur die Rahmen um Ball
und Stachelkugeln neu gemalt. Physik läuft mit 60 Schritten je Sekunde in
1/16 Punkt.

### Eigene Level

`tools/levels.txt` bearbeiten (Zeichenerklärung steht oben in der Datei), dann

```
python3 tools/make_levels.py
cd test && python3 mklevels.py && gcc -O2 -o solve solve.c && ./solve
```

Mit `KARTE=1 ./solve` zeigt der Prüfstand bei nicht schaffbaren Leveln, wohin
der Ball überhaupt kommt.

### Bauen

Wie Rechner und Metronom mit dem FreeGEOS-SDK und Open Watcom – siehe
`.github/workflows/bauen.yml`. Die Level-Texte und Level-Namen stehen in eigenen
Ressourcen (`StringsUI`, `LevelData`) und lassen sich im ResEdit übersetzen.

Kennung `GBNC`, Hersteller-ID 16506.

---
2026 © by Möllerjaner – Johannes Möller, Syhra · Apache-2.0
