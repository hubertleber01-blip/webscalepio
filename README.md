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
