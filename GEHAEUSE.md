# Decken-Uhr – Gehäuse v1 (Testversion)

![Gehäuse](bilder/gehaeuse-v1.png) ![Schnitt](bilder/gehaeuse-v1-schnitt.png)

Box 130 × 130 mm, Oberseite 15° zum Raum geneigt (Bild landet über den Köpfen statt an der Wand).
Darauf die Optikplatte mit Gewindeturm. Der Linsenhalter (75er Linse oben, 70er unten) wird in den Turm geschraubt:
**1 Umdrehung = 2,5 mm**, Linsenmitte einstellbar von ca. 75 bis 107 mm über dem Display (gemessen scharf bei ca. 92).
Die Kontermutter hält die Schärfe fest.

## Drucken (alles ohne Stützen, PLA, 0,2 mm, 3 Wände)
| Datei | Lage auf dem Druckbett |
|---|---|
| gehaeuse-box.stl | Boden unten (wie exportiert) |
| gehaeuse-optikplatte.stl | Platte unten, Turm nach oben |
| linsenhalter.stl | **umdrehen**: Linsenöffnung (breiter Griffring) unten auf dem Bett |
| kontermutter.stl | flach |
| linsen-distanzring.stl | flach |
| linsen-haltering.stl | flach |
| esp32-klemmbuegel.stl | **2×** drucken, flach |

## Schrauben
- Optikplatte auf Box: 4 × M3 × 12 (selbstschneidend in die Dome)
- Haltering auf Linsenhalter: 3 × M3 × 8
- ESP32-Klemmbügel: 4 × M3 × 10
- Buzzer: 2 × M3 × 8 mit großer Scheibe (DIN 9021, Ø 9) als Klemme an der Platinenkante
- Display: Messing-Abstandshalter abschrauben. Das Display von oben mit den 4 kleinen M2-Schrauben, die vorn am Display waren, direkt in die 4 Kunststoffsäulen schrauben (die schneiden sich ihr Gewinde selbst). Ein Tropfen Heißkleber zusätzlich ist ok.
- Gestensensor: 2 × M2.5 × 8 in den schrägen Träger hinter dem Frontfenster

## Zusammenbau
1. ESP32 **umgedreht** (Stiftleisten nach oben) auf die 4 Stifte legen, USB zeigt zum Loch hinten. Mit den 2 Klemmbügeln festschrauben.
2. Buzzer in den flachen Rahmen links legen, 2 Schrauben mit Scheiben klemmen ihn. Schalllöcher sind in der linken Seitenwand.
3. Gestensensor hinter das Fenster vorn auf den schrägen Träger (10° nach oben).
4. Kabel hinten ins Display stecken und durch die Kabelöffnung führen, dann das Display von oben auf die 4 Säulen schrauben (Stecker zeigt zur Kabelöffnung).
5. Platte auf die Box, 4 Schrauben.
6. 70er Linse in den Linsenhalter (liegt auf der Lippe), Distanzring drauf, 75er Linse drauf, Haltering mit 3 Schrauben. Wackeln die Linsen etwas, einen dünnen Papierring unter den Haltering legen.
7. Kontermutter auf den Turm legen, Linsenhalter von oben in den Turm schrauben. Licht aus, drehen bis die Uhr scharf ist, Kontermutter gegen den Halter festdrehen.

Prüfung (virtueller Zusammenbau, `quelle/pruefung_v1.py`): alle Teile sind ein geschlossener Körper, Gewinde greift bei jeder Höhe ohne Überschneidung (Gegenprobe mit falsch verdrehtem Gewinde stößt an), Platte und Box kollisionsfrei, Linsen und Ringe passen.
