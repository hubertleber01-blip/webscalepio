# WebScale

WLAN-Waage mit ESP8266 (ESP-12E) und HX711: Weboberfläche, LCD, MQTT und HTTP-API.

> **English:** WebScale is firmware for a WiFi scale based on an ESP8266 (ESP-12E) and an HX711 load cell amplifier.
> It weighs, counts parts, calculates the remaining length of fabric on a roll and doses through a valve.
> It has a web interface, a 20x4 LCD, MQTT and an HTTP/JSON API, and is built with PlatformIO.
> The user interface and documentation are in German.

![Weboberfläche im Modus Zählen](docs/images/waage-zaehlen.png)

## Funktionen

- **Waage:** Netto, Brutto und Tara
- **Zählen:** Stückzahl über das Stückgewicht
- **Stoff:** Meter auf dem Ballen aus Gewicht, Wickelkern und Stoffgewicht
- **Dosieren:** Sollmenge über ein Ventil abfüllen

## Anschlüsse

| Bauteil | Signal | ESP8266 |
|---|---|---|
| HX711 | DOUT | GPIO 4 |
| HX711 | SCK | GPIO 5 |
| LCD 20x4 (I2C) | SDA | GPIO 12 |
| LCD 20x4 (I2C) | SCL | GPIO 13 |
| Dosierventil | Steuerung | GPIO 16 |

Kabelfarben: [AnschlussWaage.txt](AnschlussWaage.txt) und [AnschlussDisplay.txt](AnschlussDisplay.txt).

## Platine

![Bestückungsseite der Platine](docs/images/platine.png)

Alles liegt in [hardware/](hardware/), erstellt mit [EasyEDA](https://easyeda.com/) (Standard Edition):

| Datei | Inhalt |
|---|---|
| [Schaltplan (PDF)](hardware/Schematic_BoxElektronik-Waage-ESP8266-SMD_2026-12-15.pdf) | Schaltplan zum Ansehen |
| [Waage.json](hardware/Waage.json) | Schaltplan für EasyEDA |
| [PCB_Waage.json](hardware/PCB_Waage.json) | Platine für EasyEDA |
| [Gerber (zip)](hardware/Gerber_BoxElektronik-Waage-ESP8266-SMD_PCB_Waage_2026-12-15.zip) | Fertigungsdaten |
| [PCB_PCB_Waage_2026-12-15.pdf](hardware/PCB_PCB_Waage_2026-12-15.pdf) | Ansicht der Platine |

| Anzahl | Bauteil | Bezeichnung |
|---|---|---|
| 1 | ESP8266 ESP-12F (SMD) | ESP8266E12 |
| 1 | HX711-Modul | auf H1 und SCALECON |
| 1 | Spannungsregler LM1117T-3.3 (TO-220) | LM1117T-3 |
| 1 | Elko 470 µF | C1 |
| 3 | Widerstand 10 kΩ, 1/8 W | R1, R2, R3 |
| 4 | Widerstand 1/4 W: 470 Ω, 1 kΩ, 2,2 kΩ, 10 kΩ | R3_470, R1_1K, R3_2K2, R2_10K |
| 1 | Transistor 2N3904 (TO-92) | T1 |
| 1 | LED 5 mm | LED-D7 |
| 1 | Taster | FLASH |
| 2 | Stiftleiste 1x4, 2,54 mm | H1 (HX711), H2 (LCD) |
| 3 | Buchsenleiste 1x6, 2,54 mm | PROG, SCALECON, SCALECON1 |
| 1 | Schraubklemme 2-polig, 5 mm | P2 (Versorgung 5 V) |
| 1 | Anschluss 2-polig | VALVE |

**Taster:** FLASH (auf älteren Platinen mit RESET beschriftet) liegt an GPIO 0 und löst keinen Neustart aus. Beim Einschalten gedrückt gehalten, startet er den
ESP8266 im Programmiermodus, zum Aufspielen über PROG.

**Ventil:** Der Anschluss VALVE ist nur ein Signalausgang: 5 V über 2,2 kΩ, vom Transistor nach GND geschaltet.
Ein Ventil braucht dahinter ein Relaismodul oder eine Treiberstufe mit eigener Versorgung. Das Signal ist
gegenüber GPIO 16 invertiert: GPIO 16 HIGH bedeutet Ausgang LOW.

## Bauen und Aufspielen

Mit [PlatformIO](https://platformio.org/):

```sh
pio run -e esp12e                  # bauen
pio run -e esp12e -t upload        # über USB aufspielen
pio run -e esp12e-speicher         # Variante mit mehr freiem Speicher
```

Die Webseiten aus `data/` werden beim Bauen in die Firmware gepackt.

Die Version steht in `platformio.ini` unter `[common] version`.

## Dokumentation

- [Benutzerhandbuch](Usermanual.md) ([PDF](Usermanual.pdf)), beginnt mit der ersten Inbetriebnahme
- [HTTP-API und MQTT](API.md) ([PDF](apidoku.pdf))

`python3 tools/build_manual.py` erzeugt die PDFs neu.

## Sicherheit

Die Waage hat keine Anmeldung. Wer im selben Netz ist, kann sie bedienen und umstellen. Nur in einem
vertrauenswürdigen Netz betreiben und nicht ins Internet freigeben. Beim Dosieren ersetzt sie keinen Not-Aus.

## Lizenz

Copyright (C) 2025-2026 Dipl.Ing.Leber GesmbH

[GNU General Public License v3.0](LICENSE)
