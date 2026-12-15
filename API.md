# WebScale API

Alle Endpunkte sind `GET`, antworten mit JSON und senden `Access-Control-Allow-Origin: *`.
Gewichte sind immer Gramm. `displayunit` und `decimals` sagen nur, wie die Waage selbst anzeigt.

Die Waage bedient nur einen Client gleichzeitig: Anfragen nacheinander stellen, nicht parallel,
und mit 300 bis 500 ms Abstand abfragen.

Schreibende Aufrufe antworten mit `{"Result":1}` oder `{"Result":0}`, teils mit `"error":"..."`.

## Messwerte

### GET /api/scale

```json
{
  "isready": 1,
  "stable": true,
  "scale": 96.89,
  "uptime": "00:12:04",
  "offset": 172727,
  "weight": 1248.50,
  "net": 1248.50,
  "count": 4,
  "mode": 1,
  "tare": 0.00,
  "referenceWeight": 298.85,
  "coreweight": 180.00,
  "gpm": 160.00,
  "fabricweight": 1068.50,
  "meters": 6.68,
  "unit": "g",
  "displayunit": "g",
  "decimals": 2,
  "time": "17:45:01"
}
```

| Feld | Bedeutung |
|---|---|
| `isready` | 1, wenn die Wägezelle angeschlossen ist |
| `stable` | `true`, wenn das Gewicht seit 1 s innerhalb von 3 g ruhig ist |
| `weight` | Brutto in g, die gesamte Last auf der Waage |
| `net` | Netto in g, also `weight` minus `tare`. Diesen Wert im Shop verwenden |
| `count` | Stückzahl, nur im Zählmodus (`mode` 1), sonst 0 |
| `mode` | 0 Waage, 1 Zählen, 2 Dosieren, 3 Stoffballen |
| `tare` | Tara in g, per `/api/doTare` oder `var=Tare` gesetzt |
| `referenceWeight` | Gewicht pro Stück in g |
| `coreweight` | Gewicht des Wickelkerns in g |
| `gpm` | Stoffgewicht in g pro Meter |
| `fabricweight` | `net` minus `coreweight`, nie unter 0 |
| `meters` | `fabricweight` geteilt durch `gpm` |

Für einen Shop nur Werte übernehmen, wenn `stable` `true` ist.

### MQTT

Die Waage sendet alle 500 ms auf `<topic>/weight`, verschachtelt unter der Client-ID
(`{"webscale-16f4ca":{...}}`). `<topic>/connection` ist `online` oder `offline`.

Gesendet werden nur die Prozessdaten des aktiven Modus. Immer dabei sind `mode`, `stable`, `net`,
`unit` und `time`, dazu je nach `mode`:

| `mode` | Zusätzliche Felder |
|---|---|
| `normal` | `weight`, `tare` |
| `counting` | `count`, `referenceWeight`, `tare` |
| `dosing` | `tare`, `dosestate`, `dosetarget`, `dosed`, `doserate`, `valve` |
| `fabric` | `fabricweight`, `meters`, `coreweight`, `gpm` |

Beispiel im Modus `fabric`:

```json
{"webscale-16f4ca":{"mode":"fabric","stable":true,"net":12345.50,"fabricweight":12165.50,"meters":76.03,"coreweight":180.00,"gpm":160.00,"unit":"g","time":"17:45:01"}}
```

### GET /api/diag

Gerätezustand: `version`, `mac`, `ssid` (das verbundene WLAN), `ip`, `hostname` (mDNS-Name), `gateway`, `mask`, `dns`, `dhcp`, `bssid`, `channel`,
`rssi`, `apmode`, `mqtt`, `hx711`, `calibrationfactor`, `millis`, `freeheap`, `resetreason`,
`exccause`, `epc1`, `wifistatus`, `wififailstatus`, `wifitries`, `loopmaxms`.

`wifitries` listet die Verbindungsversuche beim Start mit `ssid`, `status` (3 verbunden, 1 nicht gefunden,
6 Passwort falsch, sonst keine Verbindung), Trennungsgrund `reason` des ESP8266 und Dauer `ms`.

`loopmaxms` ist die längste Laufzeit der Hauptschleife seit der letzten Abfrage.

### GET /api/sysinfo

Systeminformation in den Gruppen `Hardware`, `FileSystem`, `Network`, `Funktion`, `MQTT` und `Update`, dazu
`Uptime`, `UptimeS` (Sekunden) und `Time`. Größen in Byte. Passwörter sind nicht enthalten. Die Seite
`/sysinfo.html` zeigt diese Werte an.

## Bedienen

### GET /api/doTare

Mit Last merkt sich die Waage das aktuelle Gewicht als `tare`, `net` wird damit 0. Liegen höchstens
20 g auf oder ist das Gewicht negativ, setzt sie stattdessen den Nullpunkt neu und `tare` auf 0.

Das wird erst in der nächsten Schleife ausgeführt und dauert etwa 1 s. Vorher kann `/api/scale` noch
den alten Wert liefern.

### GET /api/reboot

Antwortet mit `{"Result":1}` und startet nach 1 s neu.

### GET /api/factoryreset?confirm=yes

Formatiert LittleFS, schreibt eine neue `config.json` nur mit den WLAN-Zugangsdaten und startet neu.
Kalibrierung, MQTT und alle anderen Einstellungen gehen verloren. Ohne `confirm=yes` passiert nichts.

## Kalibrieren

Zwei Schritte in dieser Reihenfolge. Jeder Schritt blockiert die Waage etwa 1 s, daher ein
Timeout von mindestens 15 s verwenden.

| Aufruf | Wirkung |
|---|---|
| `GET /api/calibrate?step=zero` | Leere Waage: setzt den Nullpunkt |
| `GET /api/calibrate?step=weight&grams=500` | Bekanntes Gewicht liegt auf: berechnet und speichert den Faktor |

Erfolg bei `weight`: `{"Result":1,"factor":96.89}`.

Mögliche Fehler, immer als `{"Result":0,"error":"..."}`:

- `Zuerst den Nullpunkt setzen`
- `Referenzgewicht muss groesser als 0 sein`
- `Kein Gewicht erkannt`
- `Waegezelle nicht angeschlossen`
- `Parameter step fehlt: zero oder weight`

Nach `step=zero` ohne zweiten Schritt bleibt der alte Faktor gültig, nur der Nullpunkt ist neu.

`/api/eichen?eichgewicht=...` bleibt für alte Clients erhalten und nutzt dieselbe Logik, antwortet
aber mit Text. Für neue Einbindungen `/api/calibrate` verwenden.

## Konfiguration

### GET /api/getconfig?item=scale

```json
{
  "scalemode": 1,
  "modename": "counting",
  "unitname": "g",
  "weigthfactor": 96.89,
  "tareonstart": 0,
  "tareweigth": 0.00,
  "referenceweight": 298.85,
  "units": 1,
  "commas": 2
}
```

`units` ist hier der interne Wert: 0 mg, 1 g, 2 kg. Einfacher ist `unitname`.

`lcd` ist `true`, wenn die LCD-Anzeige eingeschaltet ist.

### GET /api/getconfig?item=mqtt

```json
{
  "server": "192.168.99.30",
  "port": 1883,
  "topic": "webwaage",
  "clientid": "webscale",
  "connected": true
}
```

### GET /api/getconfig?item=wifi und GET /api/wifi

Liefern `{"ssid":"Zuhause","max":5,"networks":["Zuhause","Werkstatt"]}`. `networks` sind die
gespeicherten WLANs in der Reihenfolge, in der die Waage sie beim Start probiert, `ssid` ist das erste
davon, `max` die Höchstzahl. Die Passwörter werden nicht ausgegeben.

### GET /api/config.json

Alle Einstellungen samt Kalibrierung als Datei `webscale-<MAC-Ende>-config.json`, aufgebaut wie die
`config.json` auf der Waage. **Enthält die WLAN-Passwörter im Klartext**, abrufbar für jeden im selben Netz.
Als einziger Aufruf ohne CORS-Freigabe, damit fremde Webseiten die Datei nicht lesen können.

### GET /api/setconfig

| Parameter | Werte |
|---|---|
| `var=Mode` | zusammen mit einem oder mehreren der folgenden, auch alle in einem Aufruf |
| `mode` | `normal`, `counting`, `dosing`, `fabric` |
| `units` (oder `unit`) | `0.001` mg, `1` g, `1000` kg |
| `commas` | `0` bis `3` |
| `taraonstart` | `true`, `false` |
| `tare`, `reference` | Wie `var=Tare` und `var=ReferenceWeight` |
| `lcd`, `coreweight`, `gpm` | Wie `var=Display` und `var=Fabric` |
| `var=Tare&value=25.5` | Tara in g von Hand setzen |
| `var=ReferenceWeight&value=2.5` | Gewicht pro Stück in g |
| `var=ReferenceFromCount&pieces=10` | Gewicht pro Stück aus der aufliegenden Menge berechnen |
| `var=Fabric&coreweight=180&gpm=160` | Wickelkern und Stoffgewicht, einzeln oder zusammen |
| `var=CoreFromScale` | Aktuelles Gewicht als Wickelkern übernehmen. Nur wenn `stable` und mehr als 20 g, sonst `Result` 0 |
| `var=MQTT&server=...&port=1883&topic=...&clientid=...` | MQTT, einzeln oder zusammen, gilt sofort. Leerer `server` schaltet MQTT ab |
| `var=Display&lcd=false` | LCD-Anzeige ein (`true`) oder aus (`false`), gilt sofort und bleibt gespeichert |
| `var=WLAN&count=2&ssid0=...&pwd0=...&ssid1=...&pwd1=...` | Ganze WLAN-Liste ersetzen (1 bis 5), gilt nach dem Neustart |
| `var=WLAN&ssid=...&pwd=...` | Nur das erste WLAN ändern, gilt nach dem Neustart |

Maximal 63 Zeichen `server`, 29 Zeichen `topic` und 24 Zeichen `clientid`. Die Waage hängt an die
Client-ID die letzten sechs Stellen der MAC an.

Bei `var=WLAN` Werte mit `encodeURIComponent` kodieren. Maximal 32 Zeichen SSID und 63 Zeichen
Passwort, längere Werte werden mit `Result` 0 abgelehnt. Jeder Name darf
in der Liste nur einmal vorkommen. Mit `ssid` und `pwd` ohne Nummer lässt ein leeres `pwd` das Passwort
unverändert. In der Liste bedeutet ein leeres `pwdN` ein offenes WLAN. Soll das gespeicherte Passwort
bleiben, zusätzlich `oldN` mitgeben: die Position (ab 0) des WLANs in der bisherigen Liste.

## Dosieren

Das Dosierventil hängt an GPIO16. Der Modus `dosing` muss aktiv sein.

| Aufgabe | Aufruf | Wirkung |
|---|---|---|
| Gewicht setzen | `GET /api/setconfig?var=Dosing&dosetarget=250` | Speichert die Sollmenge dauerhaft |
| Starten | `GET /api/dosing?action=start` | Startet mit der gespeicherten Sollmenge |
| Starten mit Menge | `GET /api/dosing?action=start&target=100` | Startet einmalig mit dieser Menge, ohne sie zu speichern |
| Abbrechen | `GET /api/dosing?action=stop` | Schließt das Ventil, funktioniert immer |
| Zustand lesen | `GET /api/scale` | Siehe unten |

Der Start braucht eine ruhige Waage. Die aktuelle Last wird zum Ausgangswert, ein Behälter muss also
nicht tariert sein.

`/api/scale` meldet `dosestate`, `dosetarget`, `dosed`, `doserate` (g/s), `valve` und `doseerror`.
`dosetarget` ist im Ruhezustand die gespeicherte Sollmenge, sonst die des laufenden Vorgangs.
`dosestate` ist `idle`, `running`, `settling`, `done`, `stopped` oder `error`.

Das Ventil schließt bei Erreichen von Sollmenge minus Nachlauf minus Durchfluss mal Vorhaltezeit. Die
Vorhaltezeit ist die Schaltzeit plus die Zeit, die das Erkennen über die Messwerte braucht. Der
Durchfluss wird über die letzte Sekunde gemessen. Danach wartet `settling`, bis das
Gewicht ruhig ist, und `dosed` zeigt die wirklich dosierte Menge.

Nach dem Lauf bleibt das Ergebnis stehen. Wird der Behälter abgenommen, geht `dosestate` zurück auf
`idle`: Das Gewicht ist ruhig, liegt unter 20 g und ist um mindestens 5 g gesunken. Das gilt auch nach
`stopped` und `error`.

Abbruch mit `error`, Ventil zu:

- `Zeitlimit erreicht`: `dosetimeout` überschritten
- `Kein Durchfluss`: 10 s lang kein Anstieg um mindestens 1 g
- `Keine Messwerte`: 2 s lang kein Wert von der Wägezelle

Das Ventil schließt auch bei Moduswechsel, OTA-Update und Neustart. Während einer Dosierung sind
Tarieren und Kalibrieren gesperrt, MQTT-Reconnect und NTP pausieren.

Einstellungen: `GET /api/setconfig?var=Dosing&dosetarget=100&doseoverrun=5&dosetimeout=60&valvems=50&valveactivehigh=true`,
einzeln oder zusammen. Sie stehen in `/api/getconfig?item=scale`.

## Stoffballen

`GET /api/setconfig?var=Mode&mode=fabric` schaltet den Modus ein.

Kerngewicht (Standard 180 g) und Stoffgewicht (Standard 160 g/m) bleiben gespeichert, auch über
Neustarts, bis sie neu gesetzt werden. `coreweight` muss mindestens 0 sein, `gpm` größer als 0.

Automatische Nullstellung: Liegt das Gewicht in diesem Modus ruhig innerhalb von ±20 g, stellt die
Waage alle 5 s auf 0 nach. Das wird nicht gespeichert und gilt nur im Stoffballen-Modus.

Das LCD zeigt das Gewicht in kg und die Menge in m. Die Nachkommastellen des Gewichts folgen `commas`.

## Einbindung in den Shop

```js
async function readWeight(baseUrl) {
  const response = await fetch(baseUrl + '/api/scale', {
    signal: AbortSignal.timeout(6000),
  });
  const data = await response.json();
  return data.stable ? data.net : null;
}
```

Wichtig für die Planung:

- **HTTPS:** Eine Shop-Seite über `https://` darf aus dem Browser die Waage über `http://` nicht
  aufrufen (Mixed Content). Die Waage kann kein HTTPS. Möglich sind ein Proxy auf einem Server im
  Netz der Waage oder der Weg über MQTT.
- **Kein Schutz:** Die API hat keine Anmeldung. Jeder im Netz, und über den Browser auch jede
  fremde Webseite, kann tarieren, kalibrieren oder neu starten. Der Code `ZZZ` schützt nur die
  Oberfläche vor versehentlichem Verstellen.
