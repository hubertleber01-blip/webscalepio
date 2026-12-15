# WebScale Benutzerhandbuch

WebScale ist eine WLAN-Waage mit Weboberfläche und LCD. Sie wiegt, zählt Teile, berechnet die Stoffmenge auf Ballen und dosiert über ein Ventil.

## Inhalt

1. [Erste Inbetriebnahme](#erste-inbetriebnahme)
2. [Bedienung im Überblick](#bedienung-im-uberblick)
3. [Die vier Betriebsarten](#die-vier-betriebsarten)
4. [Waage kalibrieren](#waage-kalibrieren)
5. [Einstellungen](#einstellungen)
6. [Netzwerk und MQTT](#netzwerk-und-mqtt)
7. [Werkseinstellungen](#werkseinstellungen)
8. [Fehlersuche](#fehlersuche)

## Erste Inbetriebnahme

Ohne gespeichertes WLAN öffnet die Waage ein eigenes Netz, über das du sie einrichtest.

1. Waage einschalten. Das LCD zeigt `WLAN CONFIGWEB`.
2. Mit Handy oder Rechner das WLAN `CONFIGWEB` verbinden. Das Passwort ist `12345678`.
3. Im Browser `http://192.168.4.30/` öffnen.
4. WLAN-Name und Passwort eintragen, dann **Speichern und neu starten** drücken.
5. Die Waage startet neu. Sobald sie verbunden ist, zeigt das LCD etwa 20 Sekunden lang den WLAN-Namen und ihre neue Adresse, zum Beispiel `IP 192.168.99.210`. Notiere sie.
6. Wieder mit dem normalen WLAN verbinden und diese Adresse im Browser öffnen.
7. Die Waage [kalibrieren](#waage-kalibrieren). Erst dann stimmen die Gewichte.

Die Waage funktioniert nur mit 2,4-GHz-WLAN. Der Name darf bis zu 32 Zeichen lang sein, das Passwort bis zu 63.

Statt der IP-Adresse kannst du auch den Namen der Waage verwenden, zum Beispiel `http://webscale-16f4ca.local/`. Er ist bei jeder Waage anders, enthält die letzten sechs Stellen der MAC-Adresse und steht auf der Seite **Netzwerk** unter **Verbindung**. Der Name bleibt auch nach einem WLAN-Wechsel gleich. Das funktioniert nur im selben Netz wie die Waage und nicht auf jedem Gerät. Nimm sonst die IP-Adresse.

Du kannst bis zu fünf WLANs speichern, siehe [Netzwerk und MQTT](#netzwerk-und-mqtt). Beim Start probiert die Waage sie der Reihe nach und nimmt das erste, das funktioniert. Das LCD zeigt, welches Netz sie gerade probiert und welches erreichbar war.

Ist kein WLAN erreichbar, meldet das LCD `Kein WLAN erreichbar` und die Waage öffnet wieder `CONFIGWEB`. Das dauert mindestens 30 Sekunden, bei mehreren Netzen länger. Ist dort niemand verbunden, versucht sie es alle 5 Minuten erneut.

## Bedienung im Überblick

### Weboberfläche

Oben stehen vier Seiten: **Waage**, **Einstellungen**, **Kalibrieren** und **Netzwerk**.

Einstellungen, Kalibrieren und Netzwerk fragen einmal nach dem Zugangscode `ZZZ`. Der Code gilt, bis du den Browser-Tab schließt. Er schützt nur vor versehentlichem Verstellen. Wer im selben Netz ist, kann die Waage auch ohne Code steuern.

Das Kästchen unter dem Messwert zeigt den Zustand:

| Kästchen | Bedeutung |
|---|---|
| Grün | Gewicht ist ruhig, der Wert gilt |
| Rot | Gewicht bewegt sich noch |

**Tarieren** merkt sich das Gewicht des aufgestellten Behälters als Tara. Die Anzeige zeigt dann Netto: Brutto ist die gesamte Last, Netto ist Brutto minus Tara.

Auf der leeren Waage (bis 20 g oder bei negativer Anzeige) setzt **Tarieren** den Nullpunkt neu und löscht die Tara. So löschst du auch eine Tara, nachdem du den Behälter abgenommen hast.

### LCD

Das LCD zeigt oben links die Betriebsart und oben rechts den Zustand:

| Zeichen | Bedeutung |
|---|---|
| `#` | Gewicht ist ruhig |
| Drehendes Rad aus Strichen | Gewicht bewegt sich noch |

Die Zeilen darunter hängen von der Betriebsart ab. Du findest sie im nächsten Kapitel. Die untere Zeile zeigt statt der Prozessdaten einen Hinweis, wenn etwas Wichtiges anliegt, zum Beispiel `WLAN getrennt`.

Du kannst die Waage auch ganz ohne LCD betreiben, siehe [Einstellungen](#einstellungen).

## Die vier Betriebsarten

Die Betriebsart wählst du unter **Einstellungen**, Feld **Modus**.

### Waage

Zeigt Netto, Brutto und Tara in der eingestellten Einheit.

1. Behälter aufstellen und **Tarieren** drücken. Netto steht jetzt auf 0, das Behältergewicht steht als Tara da.
2. Ware einfüllen. Netto zeigt die Ware, Brutto die gesamte Last.
3. Behälter abnehmen und auf der leeren Waage **Tarieren** drücken, um die Tara zu löschen.

```
Waage              #
Netto      1200.50 g
Brutto     1248.50 g
Tara 48.00 g
```

### Zählen

Zählt gleiche Teile über ihr Stückgewicht.

![Zählen auf der Weboberfläche](docs/images/waage-zaehlen.png)

1. Leeren Behälter auflegen und **Tarieren** drücken.
2. Eine bekannte Anzahl Teile auflegen, zum Beispiel 10.
3. Warten, bis das Kästchen grün ist.
4. Unter **Referenz aus aufgelegten Stück** die passende Taste drücken: 1, 2, 5 oder 10.

Ab jetzt zeigt die Waage die Stückzahl. Mehr Teile für die Referenz ergeben ein genaueres Ergebnis. Das Stückgewicht kannst du auch direkt unter Einstellungen eintragen.

```
Zaehlen            #
               4 Stk
84.96 g   21.2 g/Stk
Tara 0.00 g
```

### Stoff

Berechnet aus dem Gewicht eines Ballens die Stoffmenge in Metern.

![Stoffballen auf der Weboberfläche](docs/images/waage-stoff.png)

Die Rechnung lautet: **Meter = (Gewicht − Wickelkern) ÷ Stoffgewicht pro Meter**

Das Beispiel oben: (12.345,5 g − 180 g) ÷ 160 g/m = 76,03 m

Zwei Werte musst du passend zum Stoff einstellen:

| Wert | Standard | Wo einstellen |
|---|---|---|
| Wickelkern | 180 g | Einstellungen oder Taste **Leerer Ballen** |
| Stoffgewicht pro Meter | 160 g/m | Einstellungen |

Beide Werte bleiben gespeichert, bis du sie änderst.

**Kerngewicht per Taste übernehmen:**

1. Leeren Wickelkern auflegen.
2. Warten, bis das Kästchen grün ist.
3. Auf der Seite Waage unten **Leerer Ballen** drücken.

Das geht nur, wenn mehr als 20 g aufliegen.

**Automatische Nullstellung:** Liegt das Gewicht ruhig innerhalb von ±20 g, stellt sich die Waage von selbst auf 0. Das gilt nur in der Betriebsart Stoff. Sehr leichte Teile unter 20 g werden deshalb nicht angezeigt.

```
Stoffballen        #
Gewicht     12.35 kg
Menge        76.03 m
Kern 180 g  160 g/m
```

### Dosieren

Füllt über das Ventil eine Sollmenge ab und schließt von selbst.

![Dosieren auf der Weboberfläche](docs/images/waage-dosieren.png)

> **Achtung:** Die Waage ersetzt keinen Not-Aus. Die Stopp-Taste braucht eine funktionierende WLAN-Verbindung. Sorge für eine unabhängige Möglichkeit, die Zufuhr zu unterbrechen. Bleibe beim ersten Lauf in Griffweite und beginne mit einer kleinen Menge.

**Vor dem ersten Einsatz prüfen:** Das Ventil muss im Ruhezustand geschlossen sein. Ist es offen, stelle unter Einstellungen die Option **Ventil öffnet bei HIGH an GPIO16** um.

So dosierst du:

1. Unter Einstellungen die Betriebsart **Dosieren** wählen.
2. Behälter auflegen. Tarieren ist nicht nötig, die Dosierung zählt ab der aktuellen Last.
3. Warten, bis das Kästchen grün ist.
4. **Sollmenge in Gramm** eintragen. Sie wird beim Verlassen des Feldes gespeichert und erscheint auf dem LCD. Dann **Dosierung starten** drücken.
5. Die Waage zeigt die dosierte Menge, den Durchfluss in g/s und ob das Ventil offen oder geschlossen ist. Mit **Dosierung stoppen** brichst du jederzeit ab.
6. Nach dem Schließen wartet die Waage, bis das Gewicht ruhig ist. Dann zeigt sie die tatsächliche Menge.
7. Behälter abnehmen. Sobald die Waage ruhig unter 20 g liegt, geht sie zurück in den Anfangszustand und zeigt wieder das laufende Gewicht.

```
Dosieren Ventil auf -
Ist          52.40 g
Soll        100.00 g
Dosiert
```

Die Waage schließt das Ventil etwas vor der Sollmenge. Sie berücksichtigt dabei den gemessenen Durchfluss und die Ventilschaltzeit.

**Genauigkeit einstellen:** Liegt die Menge immer etwas über dem Soll, trage die Differenz unter Einstellungen als **Nachlauf** ein. Je langsamer der Durchfluss, desto genauer das Ergebnis.

Die Waage bricht ab und schließt das Ventil, wenn etwas nicht stimmt:

| Meldung | Ursache | Was tun |
|---|---|---|
| Zeitlimit erreicht | Dauert länger als das Zeitlimit | Zufuhr prüfen oder Zeitlimit erhöhen |
| Kein Durchfluss | 10 Sekunden lang kein Anstieg um mindestens 1 g | Zufuhr und Ventil prüfen |
| Keine Messwerte | 2 Sekunden lang kein Wert von der Wägezelle | Verkabelung der Wägezelle prüfen |

Das Ventil schließt auch bei einem Wechsel der Betriebsart und beim Neustart. Während einer Dosierung sind Tarieren und Kalibrieren gesperrt.

## Waage kalibrieren

Kalibriere die Waage bei der ersten Inbetriebnahme, nach Werkseinstellungen und wenn die Werte nicht mehr stimmen. Du brauchst ein Gewicht, dessen Masse du genau kennst.

![Eichdialog](docs/images/kalibrieren.png)

1. Seite **Kalibrieren** öffnen und den Code eingeben.
2. **Nullpunkt:** Waage leer räumen. Warten, bis das Kästchen grün ist. **Nullpunkt bestätigen** drücken.
3. **Referenzgewicht:** Bekanntes Gewicht auflegen und den genauen Wert in Gramm eintragen. **Referenzgewicht bestätigen** drücken.
4. **Ergebnis prüfen:** Oben sollte jetzt das Referenzgewicht stehen. Mit **Fertig** beendest du den Vorgang, mit **Neu kalibrieren** beginnst du von vorn.

Berühre die Waage während der Messung nicht. Jeder Schritt dauert etwa eine Sekunde. Ein schweres Referenzgewicht nahe am üblichen Wägebereich ergibt die beste Genauigkeit.

Der Nullpunkt gilt sofort nach Schritt 2, die neue Kalibrierung nach Schritt 3. Führe darum immer beide Schritte durch.

## Einstellungen

![Seite Einstellungen](docs/images/einstellungen.png)

Drücke nach Änderungen **Einstellungen speichern**.

| Einstellung | Bedeutung | Standard |
|---|---|---|
| Modus | Waage, Zählen, Dosieren oder Stoff | Zählen |
| Einheit | mg, g oder kg | g |
| Nachkommastellen | 0 bis 3, gilt für die Gewichtsanzeige | 2 |
| Beim Einschalten tarieren | Setzt beim Start die aktuelle Last als Null | Aus |
| LCD-Anzeige einschalten | Schaltet Anzeige und Beleuchtung ein oder aus | Ein |
| Tara | Behältergewicht in Gramm, wird auch von **Tarieren** gesetzt | 0 g |
| Gewicht pro Stück | Stückgewicht für die Betriebsart Zählen | 15 g |
| Wickelkern | Gewicht des leeren Kerns | 180 g |
| Stoffgewicht | Gewicht pro Meter Stoff | 160 g/m |
| Nachlauf | Ventil schließt um diesen Wert früher | 0 g |
| Ventilschaltzeit | Zeit, die das Ventil zum Schließen braucht | 50 ms |
| Zeitlimit | Maximale Dauer einer Dosierung | 60 s |
| Ventil öffnet bei HIGH | Passt die Software an die Verdrahtung des Ventils an | Ein |

Die Meter in der Betriebsart Stoff haben immer 2 Nachkommastellen.

**config.json herunterladen** speichert alle Einstellungen samt Kalibrierung als Datei auf deinem Gerät, zum Beispiel vor den Werkseinstellungen. Sie enthält auch die WLAN-Passwörter im Klartext, gib sie also nicht weiter. Zurückspielen kannst du die Datei nicht, sie dient zum Nachschlagen.

Unten auf der Seite startest du die Waage neu oder lädst die [Werkseinstellungen](#werkseinstellungen).

## Netzwerk und MQTT

![Seite Netzwerk](docs/images/netzwerk.png)

**WLAN ändern:** Name und Passwort eintragen und **Speichern und neu starten** drücken. Lässt du das Passwort eines gespeicherten WLANs leer, bleibt das alte erhalten.

**Mehrere WLANs:** **Weiteres WLAN hinzufügen** legt ein weiteres Netz an, höchstens fünf. Das oberste probiert die Waage zuerst. Mit den Pfeiltasten **↑** und **↓** änderst du die Reihenfolge, auch das gilt erst nach dem Speichern. **Entfernen** löscht ein Netz aus der Liste, wirksam nach dem Speichern. Die Waage wählt das Netz nur beim Start. Nach einem Ortswechsel also aus- und wieder einschalten.

**MQTT** sendet die Messwerte an einen Server, zum Beispiel für eine Auswertung oder einen Webshop.

| Feld | Bedeutung |
|---|---|
| Server | Adresse des MQTT-Servers. Leer lassen schaltet MQTT ab |
| Port | Meist 1883 |
| Topic | Oberbegriff für die Nachrichten, zum Beispiel `webwaage` |
| Client-ID | Name der Waage am Server. Die Waage hängt die letzten Stellen ihrer MAC-Adresse an |

Die Änderungen gelten sofort nach **MQTT speichern**. Unter **Verbindung** siehst du, ob die Waage verbunden ist, außerdem IP-Adresse, Signalstärke und Firmware-Version.

Die Waage sendet alle 500 ms die Daten der aktiven Betriebsart auf `<Topic>/weight`. Für die Einbindung in andere Software gibt es die technische Beschreibung in `API.md`.

**Systeminformation:** Die Taste ganz unten auf der Seite **Netzwerk** öffnet eine Übersicht mit Firmware, Speicher, Dateisystem, WLAN, Wägezelle, MQTT, Laufzeit und dem Grund des letzten Neustarts. Sie hilft bei der Fehlersuche und aktualisiert sich alle 10 Sekunden.

## Werkseinstellungen

Die Werkseinstellungen löschen alles außer den WLAN-Zugangsdaten. Dazu gehören die **Kalibrierung**, MQTT und alle Einstellungen.

1. Seite **Einstellungen** öffnen und nach unten scrollen.
2. **Werkseinstellungen laden** drücken und die Rückfrage bestätigen.
3. Die Waage startet neu und bleibt im WLAN erreichbar.
4. Die Waage neu [kalibrieren](#waage-kalibrieren) und MQTT wieder eintragen.

## Fehlersuche

| Problem | Was tun |
|---|---|
| Adresse der Waage unbekannt | Waage aus- und einschalten und nach dem Verbinden das LCD ablesen. Oder im Router nach `webscale` suchen |
| WLAN `CONFIGWEB` erscheint | Die Waage erreicht keines der gespeicherten WLANs. Reichweite und Passwort prüfen oder die Zugangsdaten über `http://192.168.4.30/` neu eintragen |
| LCD zeigt beim Start `Passwort falsch?` | Passwort dieses WLANs unter Netzwerk neu eintragen |
| LCD zeigt `WLAN getrennt` | WLAN-Router und Reichweite prüfen |
| Anzeige „Keine Verbindung zur Waage“ | Waage eingeschaltet? Ist dein Gerät im selben Netz? |
| Oberfläche reagiert träge | Signalstärke unter Netzwerk prüfen. Werte schlechter als etwa -75 dBm sind kritisch |
| Gewicht stimmt nicht | Waage [kalibrieren](#waage-kalibrieren). Prüfe die Tara, sie bleibt bis zum nächsten Tarieren gespeichert |
| Kästchen bleibt rot | Luftzug oder Erschütterung vermeiden. Die Waage muss frei stehen und darf nichts berühren |
| LCD bleibt dunkel | Unter Einstellungen **LCD-Anzeige einschalten** prüfen |
| LCD zeigt `Waegezelle fehlt` | Verkabelung der Wägezelle prüfen und die Waage neu starten |
| MQTT nicht verbunden | Serveradresse und Port unter Netzwerk prüfen. Ist der Server aus dem Netz der Waage erreichbar? |
| Stoffmenge ist 0 m | Das Gewicht liegt unter dem Wickelkern. Kerngewicht prüfen |
| Dosierung startet nicht | Betriebsart Dosieren aktiv? Ist das Kästchen grün? Sollmenge größer als der Nachlauf? |
| Ventil ist in Ruhe offen | Sofort die Zufuhr schließen. Dann die Option **Ventil öffnet bei HIGH an GPIO16** umstellen |
