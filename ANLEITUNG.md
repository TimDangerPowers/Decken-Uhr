# Decken-Uhr – Steckplan und Aufspielen (Firmware v1.1)

## Steckplan

Alle Teile laufen mit **3,3 V**. Nie an 5 V anschließen. Richte dich nach der **Beschriftung auf den Platinen**, nicht nach den Kabelfarben.

### Display (1,3", Steckkabel liegt bei)
| Display | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN | GPIO 23 |
| CLK | GPIO 18 |
| CS | GPIO 5 |
| DC | GPIO 16 |
| RST | GPIO 17 |
| BL | GPIO 4 |

### Gestensensor PAJ7620U2 (Stiftleiste anlöten)
| Sensor | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| INT | nicht anschließen |

### Buzzer (Grove-Kabel: ein Ende abschneiden)
| Grove-Ader | ESP32 |
|---|---|
| gelb (SIG) | GPIO 25 |
| rot (VCC) | 3V3 |
| schwarz (GND) | GND |
| weiß | nicht anschließen, isolieren |

Der ESP32 hat meist nur einen 3V3-Pin und wenige GND-Pins. Verbinde die 3V3-Adern mit einer kleinen Wago-Klemme und die GND-Adern mit einer zweiten.

## Aufspielen
1. Arduino IDE öffnen, unter Boardverwalter „esp32 von Espressif“ installieren.
2. Bibliotheken installieren: „Adafruit ST7735 and ST7789 Library“, „Adafruit GFX Library“, „RevEng PAJ7620“.
3. `firmware/decken_uhr/decken_uhr.ino` öffnen und oben WLAN-Name und Passwort eintragen.
4. Die Dateien `katze.h`, `tiere.h` und `ziffern.h` müssen im selben Ordner liegen (die Arduino IDE zeigt sie als weitere Reiter).
5. Board „ESP32 Dev Module“ wählen und hochladen. Wenn „Connecting…“ hängen bleibt: Taste BOOT gedrückt halten, bis „Writing at …“ losläuft.
6. Beim Start zeigt das Display kurz die IP-Adresse an. Im Browser öffnest du `http://decken-uhr.local` oder diese IP.

## Updates über WLAN
- Das WLAN wird beim ersten USB-Flashen auf dem ESP32 gespeichert. Danach darf im Sketch wieder `""` stehen.
- Die Uhr schaut beim Start und jeden Tag um 12 Uhr auf GitHub (Repo „Decken-Uhr“) nach einer neuen Version und spielt sie selbst ein. Mittags, damit sie nachts nicht neu startet.
- Auf der Webseite unter „Software“ steht die Version, und es gibt den Knopf „Jetzt nach Update suchen“.
- Neue Versionen baut GitHub automatisch, sobald sich der Sketch im Repo ändert.

## Bedienung
- **Einmal winken:** Die Uhr ist 10 Sekunden lang heller. Schläft das Tier gerade, schnurrt es, dreht sich einmal um und schläft weiter.
- **2× links oder rechts wischen:** zeigt das Datum.
- **2× hoch oder runter wischen:** zeigt die nächste Weckzeit (00 00 heißt: kein Wecker).
- **Wenn der Wecker klingelt:** Winken schlummert 9 Minuten, 2× Wischen schaltet ihn aus.
- Der Sensor reagiert nur auf eine Hand etwa 5 bis 15 cm über dem Gerät. Einzelne Wischer werden ignoriert.
- Ein kleiner Punkt oben rechts an der Decke bedeutet: Ein Wecker ist aktiv.

## Designs und Farben (Webseite)
- **Uhr-Design:** Ziffern Segment, Rund oder Dünn, oder Analoguhr klassisch, minimal oder mit 12 3 6 9.
- **Größe:** klein, mittel, groß.
- **Farben:** je ein Farbrad für Schlafenszeit, 30 Minuten vor dem Aufstehen, Aufstehzeit (1 Stunde) und tagsüber. Die Farben wechseln auch ohne Tier.
- **Gestensensor an/aus:** Häkchen unter „Anzeige“.

## Tier für die Kinder
Auswahl: Katze, Hund, Hase, Eule, T-Rex, „Jeden Tag ein anderes“ (wechselt morgens zur Aufstehzeit) oder kein Tier. Alle Tiere machen denselben Ablauf:
- **Schlafenszeit bis 30 Minuten vor dem Aufstehen:** Das Tier schläft (die Eule auf ihrem Ast), kleine „z“ steigen auf.
- **30 Minuten vorher:** Es zuckt ab und zu mit dem Ohr und öffnet kurz ein Auge.
- **Aufstehzeit:** Es wacht auf und streckt sich (der Hund macht eine Verbeugung, der Hase hüpft, die Eule breitet die Flügel aus, der T-Rex brüllt). Eine Stunde lang leuchtet alles in der Aufsteh-Farbe. Das heißt: Jetzt darf man aufstehen.
- **Tagsüber:** Es ist wach, blinzelt und bewegt sich ab und zu.
- Die Zeiten (werktags und am Wochenende) stellst du auf der Webseite ein.  Die Schlafenszeit muss vor Mitternacht liegen.

## Gehäuse
Druck und Zusammenbau: siehe [GEHAEUSE.md](GEHAEUSE.md).

## Messen (erledigt, nur zur Info)
1. **Schärfe-Abstand (mit Teststand):** Firmware aufspielen, Display von unten in die Grundplatte schrauben, Schutzfolie ab. Linse in den Ring der Ablage legen, Licht aus. Ablage in den Nuten umstecken (feiner mit den Distanzringen unter der Linse), bis die Uhrzeit an der Decke scharf ist. Dann den Abstand von der Displayoberfläche bis zur Mitte der Linse messen.
2. **Linse:** Durchmesser 70 mm ist schon gemessen. Noch fehlt die Dicke ganz am Rand und in der Mitte.
3. **ESP32:** Länge und Breite der Platine messen und ein Foto von oben machen.
4. **Gestensensor:** Foto von oben, nachdem die Stiftleiste angelötet ist.
