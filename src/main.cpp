#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESP8266WebServer.h>
#include <ArduinoOTA.h>
#include <TimeLib.h>
#include <LittleFS.h>
#include "global.h"
#include <LiquidCrystal_I2C.h>


const uint8_t chipSelect = D8;
bool sdExist = false;
const int buttonReset = D3;

int lockVal;
int PreLockVal=0;

// #include <FS.h>
#include "HX711.h"
// #include "webinterface.h"
#include "mqtt.h"
#include "settings.h"
#include "dosing.h"
#include "wifipage.h"
#include "webpages.h"
#include "xtime.h"
#include <ESP8266httpUpdate.h>
#include "waage.h"
#include "heap.h"

// Vorwaertsdeklarationen
void resetFilter();
float filterAverage();
float filterWeight(float sample);
void lcdPrint(byte row, const String& text);
void lcdClear();
void applyLcdPower();
void sendJson(const String& json);
void sendResult(bool ok);
void sendError(const String& message);
void PersistOffset();
float ToDisplayUnit(float grams);
void pulseCounter();
void handleWifiPage();
void handleNotFound();
void PrepareOTALokal();
void OLDEreignisMain();
void CalibrateZero();
String CalibrateWeight(float grams);
bool applyDisplayArg();
bool applyFabricArgs();
void api_dosing();
bool applyDosingArgs();
void api_factoryreset();
void api_configfile();
String deviceName();
void api_calibrate();
void EreignisGewicht();
void autoZero(unsigned long now);
void api_reboot();
void api_diag();
void api_tarafromcurrent();
void api_waage();
void api_wifi();
void api_sysinfo();    // sysinfo.cpp
void api_getconfig();
void lcdLine(byte row, String text);
String lcdSpread(const String& left, const String& right);
String displayWeight(float grams);
String lcdNotice();
String lcdDosingText();
String lcdStateSymbol();
void updateLCD();
bool connectWifi();
void startAccessPoint();
void api_setconfig();
String stripQuotes(String s);
String utf8ToAscii(String s);

LiquidCrystal_I2C lcd(0x27, 20, 4);
#define I2C_SDA 12 // GPIO12
#define I2C_SCL 13 // GPIO13

int pulseCount = 0;
bool doLog = false;

const unsigned long WIFI_FAST_TRY_MS = 5000;  // 1. Durchgang: so lange wird ein sichtbares WLAN probiert
const unsigned long WIFI_SLOW_TRY_MS = 10000; // danach: schwache und versteckte WLANs
const unsigned long WIFI_DHCP_MS = 10000;     // angemeldet, aber noch ohne IP: so lange insgesamt warten
const unsigned long WIFI_TOTAL_MS = 30000;    // so lange beginnt die Liste von vorn (Router startet evtl. noch)
const unsigned long WIFI_FAIL_MS = 500;       // so lange steht ein Fehlversuch im Display
const unsigned long WIFI_RESULT_MS = 1500;    // so lange steht das Ergebnis im Display
volatile bool wifiAssociated = false;         // am Sender angemeldet, IP kann noch fehlen
volatile int wifiDisconnectReason = 0;        // WiFiDisconnectReason des laufenden Versuchs
unsigned long wifiConnectedAt = 0;
String wifiTries;                             // Verbindungsversuche beim Start als JSON-Liste
const unsigned long AP_RETRY_MS = 300000;     // AP ohne Client: WLAN erneut versuchen
int wifiFailStatus = -1;                      // WiFi.status() beim Abbruch der Anmeldung
unsigned long lastApClient = 0;

const float STABLE_BAND_G = 3.0;              // Schwankung, die noch als ruhig gilt
const unsigned long STABLE_MS = 1000;         // so lange muss das Gewicht ruhig sein
const byte CAL_SAMPLES = 10;
const float MIN_CAL_FACTOR = 1.0;             // darunter liegt kein Gewicht auf
const float AUTOZERO_BAND_G = 20.0;           // Stoffballen: so nah an 0 wird nachgestellt
const float AUTOZERO_MIN_G = 0.5;
const unsigned long AUTOZERO_INTERVAL_MS = 5000;
unsigned long lastAutoZero = 0;
float stableRef = 0.0;
unsigned long stableSince = 0;
bool calZeroDone = false;
unsigned long loopMaxMs = 0;

const byte FILTER_SIZE = 10;                  // gleitender Mittelwert, ca. 1 s
const float FILTER_JUMP_G = 10.0;             // groessere Aenderung gilt als echte Laststufe
float filterBuffer[FILTER_SIZE];
byte filterCount = 0;
byte filterPos = 0;
byte filterOutliers = 0;

void resetFilter() {
  filterCount = 0;
  filterPos = 0;
  filterOutliers = 0;
}

float filterAverage() {
  float sum = 0.0;
  for (byte i = 0; i < filterCount; i++) sum += filterBuffer[i];
  return sum / filterCount;
}

// Ein einzelner Ausreisser wird verworfen, zwei in Folge starten den Mittelwert neu
float filterWeight(float sample) {
  if (filterCount > 0 && fabs(sample - filterAverage()) > FILTER_JUMP_G) {
    if (++filterOutliers < 2) return filterAverage();
    resetFilter();
  } else {
    filterOutliers = 0;
  }
  filterBuffer[filterPos] = sample;
  filterPos = (filterPos + 1) % FILTER_SIZE;
  if (filterCount < FILTER_SIZE) filterCount++;
  return filterAverage();
}
const byte LCD_COLS = 20;
const char LCD_BACKSLASH = 1;                 // Der LCD-Zeichensatz hat an dieser Stelle ein Yen-Zeichen
byte lcdBackslashGlyph[8] = { 0b00000, 0b10000, 0b01000, 0b00100, 0b00010, 0b00001, 0b00000, 0b00000 };
const unsigned long LCD_IP_MS = 20000;        // so lange stehen WLAN und IP nach dem Verbinden im Display
String lcdLines[4];

void lcdPrint(byte row, const String& text) {
  if (!ConfigDisplay.lcdEnabled) return;
  lcd.setCursor(0, row);
  lcd.print(text);
}

void lcdClear() {
  if (!ConfigDisplay.lcdEnabled) return;
  lcd.clear();
  for (String& line : lcdLines) line = "";
}

void applyLcdPower() {
  if (ConfigDisplay.lcdEnabled) {
    lcd.display();
    lcd.backlight();
  } else {
    lcd.noDisplay();
    lcd.noBacklight();
  }
}

void sendJson(const String& json) {
  trackHeap();
  server.sendHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  server.send(200, "application/json", json);
}

void sendResult(bool ok) {
  sendJson(ok ? "{\"Result\":1}" : "{\"Result\":0}");
}

void sendError(const String& message) {
  sendJson("{\"Result\":0,\"error\":\"" + message + "\"}");
}

const char* UnitName() {
  if (ConfigApp.Unit == 0) return "mg";
  if (ConfigApp.Unit == 2) return "kg";
  return "g";
}

const char* ModeName() {
  if (ConfigApp.ScaleMode == 1) return "counting";
  if (ConfigApp.ScaleMode == 2) return "dosing";
  if (ConfigApp.ScaleMode == MODE_FABRIC) return "fabric";
  return "normal";
}

float FabricWeight(float net) {
  return max(net - ConfigFabric.coreWeight, 0.0f);
}

float FabricMeters(float net) {
  return FabricWeight(net) / ConfigFabric.gramsPerMeter;
}

void setTare(float grams) {
  ScaleVal.Tare = grams;
  ConfigApp.tareweigth = grams;
}

// Leere Waage: Nullpunkt setzen. Mit Behaelter: sein Gewicht als Tara merken.
// Negative Werte heissen: der Nullpunkt liegt daneben, ein Behaelter wiegt nie unter 0.
void takeTare() {
  if (ScaleVal.Weigth <= AUTOZERO_BAND_G) {
    scale.tare();
    setTare(0.0);
    PersistOffset();
  } else {
    setTare(scale.get_units(CAL_SAMPLES));
    SaveConfig();
  }
  resetFilter();
}

void PersistOffset() {
  ConfigApp.Offset = scale.get_offset();
  SaveConfig();
}

long PieceCount(float net) {
  if (ScaleVal.referenceWeight == 0.0) return 0;
  return round(net / ScaleVal.referenceWeight);
}

float ToDisplayUnit(float grams) {
  if (ConfigApp.Unit == 0) return grams * 1000.0;
  if (ConfigApp.Unit == 2) return grams / 1000.0;
  return grams;
}

IRAM_ATTR void pulseCounter() { 
  pulseCount++;
  doLog = true;
}

void handleWifiPage() {
  server.sendHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  server.send_P(200, "text/html", WIFI_PAGE);
}

void handleNotFound() {
  String path = server.uri();

  if (path == "/") {
    if (AccessPointMode) {
      handleWifiPage();
      return;
    }
    path = "/index.html";
  }

  for (const TWebFile& file : WEB_FILES) {
    if (path == file.path) {
      server.sendHeader(F("Content-Encoding"), F("gzip"));
      server.sendHeader(F("Cache-Control"), F("no-cache"));
      server.send_P(200, file.type, (PGM_P)file.data, file.size);
      return;
    }
  }
  server.send(404, "text/plain", "Nicht gefunden");
}

// Eindeutig je Waage, z. B. webscale-16f4ca. Gilt fuer DHCP, mDNS und OTA.
String deviceName() {
  char name[33];
  byte mac[6];
  WiFi.macAddress(mac);
  snprintf(name, sizeof(name), "%s-%02x%02x%02x", newHostname, mac[3], mac[4], mac[5]);
  return String(name);
}

void PrepareOTALokal()
{
    ArduinoOTA.setHostname(deviceName().c_str());

    ArduinoOTA.onStart([]() {
    DosingStop(ScaleVal.Weigth - ScaleVal.Tare);
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "Sketch";
    } else { // U_FS
      type = "Filesystem";
    }
    // Feedback auf dem LCD während des Updates!
    lcdClear();
    lcdPrint(0, F("OTA Update..."));
    lcdPrint(1, type);
  });

  ArduinoOTA.onEnd([]() {
    lcdClear();
    lcdPrint(0, F("Update fertig!"));
    delay(200);
    lcdPrint(2, F("Reboot .."));
    delay(1000);
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    static int lastPercent = -1;
    int currentPercent = (progress / (total / 100));

    // Nur aktualisieren, wenn sich der Wert in 10er Schritten ändert (0, 10, 20...)
    if (currentPercent % 10 == 0 && currentPercent != lastPercent) {
      lcdPrint(1, F("Update: ") + String(currentPercent) + "%   "); // Leerzeichen um alte Ziffern zu überschreiben
      lastPercent = currentPercent;
    }
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println(F("Auth Failed"));
    else if (error == OTA_BEGIN_ERROR) Serial.println(F("Begin Failed"));
    else if (error == OTA_CONNECT_ERROR) Serial.println(F("Connect Failed"));
    else if (error == OTA_RECEIVE_ERROR) Serial.println(F("Receive Failed"));
    else if (error == OTA_END_ERROR) Serial.println(F("End Failed"));
    lcdClear();
  });

  ArduinoOTA.begin();                  // startet auch mDNS, ArduinoOTA.handle() haelt es am Laufen
  MDNS.addService("http", "tcp", 80);
}



String wifiFailText(int status) {
  if (status == WL_NO_SSID_AVAIL) return "nicht gefunden";
  if (status == WL_WRONG_PASSWORD
      || wifiDisconnectReason == WIFI_DISCONNECT_REASON_AUTH_EXPIRE  // so meldet es z. B. UniFi
      || wifiDisconnectReason == WIFI_DISCONNECT_REASON_4WAY_HANDSHAKE_TIMEOUT
      || wifiDisconnectReason == WIFI_DISCONNECT_REASON_AUTH_FAIL
      || wifiDisconnectReason == WIFI_DISCONNECT_REASON_HANDSHAKE_TIMEOUT) return "Passwort falsch?";
  return "keine Verbindung";
}

void logWifiTry(const TWifiNetwork& network, int status, unsigned long ms) {
  if (wifiTries != "") wifiTries += ",";
  wifiTries += "{\"ssid\":\"" + JsonEscape(network.ssid) + "\",\"status\":" + String(status)
             + ",\"reason\":" + String(wifiDisconnectReason) + ",\"ms\":" + String(ms) + "}";
}

struct TAccessPoint
{
  int channel = 0;                     // 0: nicht sichtbar, der ESP sucht selbst
  uint8_t bssid[6];
};

// Nach dem Verbinden die Bindung an den einen Sender loesen, damit spaeter auch andere Sender gelten
void releaseBssid() {
  station_config config;
  wifi_station_get_config(&config);
  config.bssid_set = 0;
  wifi_station_set_config_current(&config);
}

bool tryNetwork(const TWifiNetwork& network, const TAccessPoint& ap, unsigned long timeoutMs) {
  WiFi.disconnect();  // sonst liefert status() noch das Ergebnis des vorigen WLANs
  delay(100);
  wifiDisconnectReason = 0;
  wifiAssociated = false;
  unsigned long start = millis();
  WiFi.begin(network.ssid, network.password, ap.channel, ap.channel ? ap.bssid : nullptr);
  int status = WL_DISCONNECTED;
  while (millis() - start < (wifiAssociated ? max(timeoutMs, WIFI_DHCP_MS) : timeoutMs)) {
    delay(50);
    status = WiFi.status();
    if (status == WL_CONNECTED || status == WL_NO_SSID_AVAIL || status == WL_WRONG_PASSWORD) break;
  }
  if (status == WL_CONNECTED) releaseBssid();
  else wifiFailStatus = status;
  logWifiTry(network, status, millis() - start);
  return status == WL_CONNECTED;
}

// Staerkster Sender je gespeichertem WLAN
void scanAccessPoints(TAccessPoint (&aps)[WIFI_MAX]) {
  int found = WiFi.scanNetworks();
  for (byte i = 0; i < WIFI_MAX; i++) {
    int best = -1000;
    for (int n = 0; i < ConfigWifi.count && n < found; n++) {
      if (WiFi.SSID(n) == ConfigWifi.networks[i].ssid && WiFi.RSSI(n) > best) {
        best = WiFi.RSSI(n);
        aps[i].channel = WiFi.channel(n);
        memcpy(aps[i].bssid, WiFi.BSSID(n), sizeof(aps[i].bssid));
      }
    }
  }
  WiFi.scanDelete();
}

// Probiert alle WLANs der Reihe nach und meldet das Ergebnis im Display
bool connectWifi() {
  if (ConfigWifi.count == 0) return false;

  WiFi.persistent(false);              // die Zugangsdaten stehen in config.json
  WiFi.setHostname(deviceName().c_str());
  Serial.println(deviceName());
  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);  // Modem-Sleep verursacht Paketverlust und hohe Latenz
  static WiFiEventHandler onDisconnect = WiFi.onStationModeDisconnected(
    [](const WiFiEventStationModeDisconnected& event) {
      wifiDisconnectReason = event.reason;
      wifiAssociated = false;
    });
  static WiFiEventHandler onConnect = WiFi.onStationModeConnected(
    [](const WiFiEventStationModeConnected&) { wifiAssociated = true; });

  unsigned long start = millis();
  lcdLine(0, F("Suche WLAN ..."));
  lcdLine(1, "");
  lcdLine(2, "");
  lcdLine(3, "");
  TAccessPoint aps[WIFI_MAX];
  WiFi.disconnect();
  scanAccessPoints(aps);

  bool fast = true;  // 1. Durchgang: nur sichtbare WLANs, kurze Wartezeit
  do {
    for (byte i = 0; i < ConfigWifi.count; i++) {
      const TWifiNetwork& network = ConfigWifi.networks[i];
      Serial.println(F("Wifi connect to: ") + String(network.ssid));
      lcdLine(0, F("Suche WLAN ") + String(i + 1) + " von " + String(ConfigWifi.count));
      lcdLine(1, network.ssid);
      lcdLine(2, F("Verbinde ..."));
      if (fast && aps[i].channel == 0) {
        wifiFailStatus = WL_NO_SSID_AVAIL;
        wifiDisconnectReason = 0;
        logWifiTry(network, wifiFailStatus, 0);
      } else if (tryNetwork(network, fast ? aps[i] : TAccessPoint(), fast ? WIFI_FAST_TRY_MS : WIFI_SLOW_TRY_MS)) {
        Serial.println(F("Wifi connection established, IP address: ") + WiFi.localIP().toString());
        Serial.println(F("Gateway: ") + WiFi.gatewayIP().toString() + ", BSSID: " + WiFi.BSSIDstr());
        lcdLine(0, F("WLAN verbunden:"));
        lcdLine(2, F("IP ") + WiFi.localIP().toString());
        delay(WIFI_RESULT_MS);
        wifiConnectedAt = millis();
        return true;
      }
      Serial.println(F("Wifi failed, status ") + String(wifiFailStatus));
      lcdLine(2, wifiFailText(wifiFailStatus));
      delay(WIFI_FAIL_MS);
    }
    fast = false;
  } while (millis() - start < WIFI_TOTAL_MS);

  lcdLine(0, F("Kein WLAN erreichbar"));
  lcdLine(1, F("Eigenes Netz:"));
  lcdLine(2, ConfigWifi.APssid);
  delay(WIFI_RESULT_MS);
  return false;
}

void startAccessPoint() {
  Serial.println(F("Start Access Point mode, SSID: ") + String(ConfigWifi.APssid));
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ConfigWifi.APssid, ConfigWifi.APpassword);
#if defined DNS
  dnsServer.start(DNS_PORT, "*", apIP);
#endif
  Serial.println(F("IP-Adresse: ") + WiFi.softAPIP().toString());
  lastApClient = millis();
}

void setup()                // Wird 1 Mal beim Start ausgefuehrt
{
  Serial.begin(115200, SERIAL_8N1, SERIAL_TX_ONLY);  // ohne Empfangspuffer, es wird nie gelesen
  Serial.println ( F("Startup"));

  pinMode(CLOCK_PIN,OUTPUT);
  pinMode(buttonReset, INPUT_PULLUP);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000L); // Setzt I2C auf 400kHz (Fast Mode)

  if (!LittleFS.begin()) {
    Serial.println(F("LittleFS Mount Failed"));
  }
  LoadConfig();
  // Erst jetzt ist die Polaritaet bekannt: vorher wuerde ein LOW-aktives Ventil kurz oeffnen
  setValve(false);
  pinMode(VALVE_PIN, OUTPUT);

  lcd.init();
  lcd.createChar(LCD_BACKSLASH, lcdBackslashGlyph);
  applyLcdPower();
  lcdClear(); // Wichtig beim Start

  // Begrüßung auf 4 Zeilen verteilt
  lcdPrint(0, F("--------------------"));
  lcdPrint(1, F("   WebScale V") + String(buildversion));
  lcdPrint(2, F("   Starte System    "));
  lcdPrint(3, F("--------------------"));

  attachInterrupt(digitalPinToInterrupt(buttonReset), pulseCounter, FALLING);
  
  ScaleVal.Mode = ConfigApp.ScaleMode;
  ScaleVal.referenceWeight = ConfigApp.referenceWeight;
  ScaleVal.Tare = ConfigApp.tareweigth;
  ScaleVal.Offset = ConfigApp.Offset;
  
  HX711_OK = (digitalRead(H1_LOADCELL_DOUT_PIN) == 0) ;   // Prüfen ob HX711 dran ist

  scale.begin(H1_LOADCELL_DOUT_PIN, H1_LOADCELL_SCK_PIN);  // sonst hängt "scale.begin" in einer Indlosschleife
  scale.set_offset ( ConfigApp.Offset );

  Serial.println(F("Free RAM: ") + String(system_get_free_heap_size()));
  AccessPointMode = !connectWifi();
  if (AccessPointMode) startAccessPoint();

  PrepareOTALokal();

  if ( !AccessPointMode ) {
    Udp.begin( localPort );
    Serial.println ( F("NTP Config") );
    // setSyncProvider(getNtpTime); -> Crash alle 5 Minuten Zeit holen
    // setSyncInterval(30);
  }

  // ServerON ---------------------------------------------------
  server.enableCORS(true);
  server.onNotFound ( handleNotFound );

  // server.on("/"               , OLDEreignisMain);
  // server.on("/index.html"     , OLDEreignisMain);
  server.on(F("/wifi")           , handleWifiPage);
  server.on(F("/api/waage.json") , api_waage);
  server.on(F("/api/getconfig")  , api_getconfig);
  server.on(F("/api/scale")      , api_waage);
  server.on(F("/api/wifi")       , api_wifi);
  server.on(F("/api/setconfig")  , api_setconfig);
  server.on(F("/api/doTare")     , api_tarafromcurrent);
  server.on(F("/api/reboot")     , api_reboot);
  server.on(F("/api/diag")       , api_diag);
  server.on(F("/api/sysinfo")    , api_sysinfo);
  server.on(F("/api/calibrate")  , api_calibrate);
  server.on(F("/api/eichen")     , EreignisGewicht);
  server.on(F("/api/fwupdate")   , handleFwUpdate);
  server.on(F("/api/factoryreset"), api_factoryreset);
  server.on(F("/api/config.json"), api_configfile);
  server.on(F("/api/dosing")     , api_dosing);
  
  
  server.begin();  // Starte den Server
  Serial.println(F("HTTP server started"));

  #if defined MQTT
  if ( !AccessPointMode ) {
    setupMQTT();
  }  
  #endif

  HX711_OK=scale.is_ready();
  
  if (HX711_OK){
    scale.set_scale(ConfigApp.GewichtFaktor);
    if (ConfigApp.TareOnStart) {
      scale.tare();
      setTare(0.0);
    }  
  } else { 
    Serial.println(F("HX711 not connected"));
  }
}

boolean LogSchreiben(String Daten) // Schreibt eine Zeile in die LogDatei
{
  // bool bok;
  return true;
}

void OLDEreignisMain()
{
  server.sendHeader(F("Cache-Control"), F("no-cache"));
  server.send(200, "text/html", "Missing file /index.html"); // webHTML);
}

// Nullpunkt setzen, der bisherige Faktor bleibt bis zum Gewichtspunkt gueltig
void CalibrateZero()
{
  Serial.println ( F("Calibrate zero") );
  lcdLine(2, F("Misst, bitte warten"));
  scale.tare(CAL_SAMPLES);
  PersistOffset();
  resetFilter();
  calZeroDone = true;
}

// Liefert "" bei Erfolg, sonst den Fehlertext
String CalibrateWeight(float grams)
{
  if (!calZeroDone) return "Zuerst den Nullpunkt setzen";
  if (grams <= 0.0) return "Referenzgewicht muss groesser als 0 sein";

  lcdLine(2, F("Misst, bitte warten"));
  double factor = scale.get_value(CAL_SAMPLES) / grams;
  if (fabs(factor) < MIN_CAL_FACTOR) return "Kein Gewicht erkannt";

  ConfigApp.GewichtFaktor = factor;
  ConfigApp.Offset = scale.get_offset();
  scale.set_scale(factor);
  resetFilter();
  SaveConfig();
  calZeroDone = false;
  Serial.println ( F("Calibrated, factor ") + String(factor) );
  return "";
}

bool applyDisplayArg()
{
  String lcdArg = server.arg(F("lcd"));
  if (lcdArg != "true" && lcdArg != "false") return false;
  bool enabled = lcdArg == "true";
  if (enabled != ConfigDisplay.lcdEnabled) {
    ConfigDisplay.lcdEnabled = enabled;
    applyLcdPower();
    lcdClear();
  }
  return true;
}

bool applyFabricArgs()
{
  bool hasCore = server.hasArg(F("coreweight"));
  bool hasGpm = server.hasArg(F("gpm"));
  float core = server.arg(F("coreweight")).toFloat();
  float gpm = server.arg(F("gpm")).toFloat();
  if (!hasCore && !hasGpm) return false;
  if ((hasCore && core < 0.0) || (hasGpm && gpm <= 0.0)) return false;
  if (hasCore) ConfigFabric.coreWeight = core;
  if (hasGpm) ConfigFabric.gramsPerMeter = gpm;
  return true;
}

// /api/dosing?action=start&target=100, /api/dosing?action=stop
void api_dosing()
{
  String action = server.arg(F("action"));
  float net = ScaleVal.Weigth - ScaleVal.Tare;

  if (action == "stop") {
    DosingStop(net);
    sendResult(true);
  } else if (action == "start") {
    if (ScaleVal.Mode != 2) {
      sendError(F("Waage ist nicht im Dosiermodus"));
      return;
    }
    if (!HX711_OK) {
      sendError(F("Waegezelle nicht angeschlossen"));
      return;
    }
    float target = server.hasArg(F("target")) ? server.arg(F("target")).toFloat() : ConfigDosing.target;
    String error = DosingStart(target, net, ScaleVal.Stable, millis());
    if (error != "") {
      sendError(error);
    } else {
      sendResult(true);
    }
  } else {
    sendError(F("Parameter action fehlt: start oder stop"));
  }
}

bool applyDosingArgs()
{
  float target = server.hasArg(F("dosetarget")) ? server.arg(F("dosetarget")).toFloat() : ConfigDosing.target;
  float overrun = server.hasArg(F("doseoverrun")) ? server.arg(F("doseoverrun")).toFloat() : ConfigDosing.overrun;
  long timeout = server.hasArg(F("dosetimeout")) ? server.arg(F("dosetimeout")).toInt() : ConfigDosing.timeoutSeconds;
  long valveMs = server.hasArg(F("valvems")) ? server.arg(F("valvems")).toInt() : ConfigDosing.valveMs;
  if (target <= 0.0 || overrun < 0.0 || overrun >= target || timeout < 1 || timeout > 3600) return false;
  if (valveMs < 0 || valveMs > 5000) return false;
  ConfigDosing.target = target;
  if (server.hasArg(F("dosetarget")) && !DosingActive()) {
    // Neue Sollmenge: die Anzeige des letzten Laufs passt nicht mehr
    dosingState = DOSE_IDLE;
    doseError = "";
  }
  ConfigDosing.overrun = overrun;
  ConfigDosing.timeoutSeconds = timeout;
  ConfigDosing.valveMs = valveMs;
  if (server.hasArg(F("valveactivehigh")) && !DosingActive()) {
    ConfigDosing.valveActiveHigh = server.arg(F("valveactivehigh")) == "true";
    setValve(false);
  }
  return true;
}

// Aktuelle Konfiguration als Datei, mit WLAN-Passwoertern. Daher ohne CORS: fremde Webseiten duerfen sie nicht lesen.
void api_configfile()
{
  HeapSelectIram iram;
  JsonDocument doc;
  BuildConfig(doc);
  String json;
  serializeJsonPretty(doc, json);
  server.sendHeader(F("Content-Disposition"), "attachment; filename=\"" + deviceName() + "-config.json\"");
  server.enableCORS(false);
  sendJson(json);
  server.enableCORS(true);
}

// /api/factoryreset?confirm=yes: alles ausser den WLAN-Zugangsdaten loeschen
void api_factoryreset()
{
  if (server.arg(F("confirm")) != "yes") {
    sendError(F("Parameter confirm=yes fehlt"));
    return;
  }
  if (!FactoryReset()) {
    sendError(F("Werkseinstellungen konnten nicht geschrieben werden"));
    return;
  }
  sendResult(true);
  delay(1000);
  ESP.restart();
}

// /api/calibrate?step=zero, danach /api/calibrate?step=weight&grams=500
void api_calibrate()
{
  if (!HX711_OK) {
    sendError(F("Waegezelle nicht angeschlossen"));
    return;
  }
  if (DosingActive()) {
    sendError(F("Dosierung laeuft"));
    return;
  }
  String step = server.arg(F("step"));
  if (step == "zero") {
    CalibrateZero();
    sendResult(true);
  } else if (step == "weight") {
    String error = CalibrateWeight(server.arg(F("grams")).toFloat());
    if (error != "") {
      sendError(error);
    } else {
      sendJson("{\"Result\":1,\"factor\":" + String(ConfigApp.GewichtFaktor) + "}");
    }
  } else {
    sendError(F("Parameter step fehlt: zero oder weight"));
  }
}

void EreignisGewicht()  
{
  //-------- Waage calibrieren ---------------------------------
  if (server.hasArg(F("eichgewicht")))         // http://<ip address>/gewicht.php?eichgewicht=0
  { 
    if (server.arg(F("eichgewicht")) == "0") { // Leere Waage
      CalibrateZero();
    } else {
      CalibrateWeight(server.arg(F("eichgewicht")).toFloat());
    }
  }

  //-------- Zeile für Log Datei empfangen ---------------------------------
  if (server.arg(F("Artikel")) != "") {  // http://<ip address>/gewicht.php?Artikel=Schrauben&Gewicht=256,8+g
    String Daten = server.arg(F("Artikel")) + "\t";
    String GewichtMitEinheit = server.arg(F("Gewicht"));
    GewichtMitEinheit.replace(" ", "\t");
    Daten = Daten + GewichtMitEinheit;
    LogSchreiben(Daten);
  }

  String Antwort = String(reading);
  
  if (!HX711_OK) Antwort = "HX711";
  server.sendHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  server.send(200, "text/plain", Antwort); // Antwort an Internet Browser senden
}

// Stoffballen: Drift der leeren Waage nachfuehren. Nur im RAM, damit der Flash nicht staendig beschrieben wird.
void autoZero(unsigned long now)
{
  float weight = ScaleVal.Weigth;
  if (ScaleVal.Mode != MODE_FABRIC || !ScaleVal.Stable || calZeroDone) return;
  if (fabs(weight) > AUTOZERO_BAND_G || fabs(weight) < AUTOZERO_MIN_G) return;
  if (now - lastAutoZero < AUTOZERO_INTERVAL_MS) return;

  lastAutoZero = now;
  scale.set_offset(scale.get_offset() + lround(weight * scale.get_scale()));
  ScaleVal.Offset = scale.get_offset();
  ScaleVal.Weigth = 0.0;
  stableRef = 0.0;
  resetFilter();
}

/* MAIN LOOP ------------------------------------------------------ */
unsigned long PrevGetValue = 0;
unsigned long Timeout = 250;
int clock_info = LOW;
bool lcdonoff=false;

void loop()
{
  unsigned long currentMillis = millis();

  yield();
  ArduinoOTA.handle();

  if ( tariere ) {
    tariere = false;
    server.handleClient();
    Serial.print(F("Take tareweigth.."));
    takeTare();
    Serial.println(F(".. Done tare"));
  }

  if (HX711_OK) {
    if (scale.is_ready()) {
      float rawWeight = scale.get_units(1);
      DosingSample(rawWeight - ScaleVal.Tare, currentMillis);
      reading = filterWeight(rawWeight);

      ScaleVal.IsReady = HX711_OK;
      ScaleVal.Scale   = scale.get_scale();
      ScaleVal.Offset  = scale.get_offset();
      ScaleVal.Weigth  = reading;
      if (fabs(reading - stableRef) > STABLE_BAND_G) {
        stableRef = reading;
        stableSince = currentMillis;
      }
      ScaleVal.Stable = currentMillis - stableSince >= STABLE_MS;
      autoZero(currentMillis);
      ScaleVal.LockVal = lockVal;
    }
  }
  if ( doLog ) {
    doLog = false;
    Serial.println ( F("PulseCounter:")+ String(pulseCount));
    Serial.println ( F("Free RAM:") + String(system_get_free_heap_size()));
  }
  updateLoop();

  server.handleClient();
  DosingWatch(ScaleVal.Weigth - ScaleVal.Tare, ScaleVal.Stable, currentMillis);

  if ( !AccessPointMode ) {
    if ( !DosingActive() ) ntptimeloop( currentMillis );
  } else if ( ConfigWifi.count > 0 ) {
    if ( WiFi.softAPgetStationNum() > 0 ) {
      lastApClient = currentMillis;
    } else if ( currentMillis - lastApClient > AP_RETRY_MS ) {
      Serial.println ( F("AP idle, retry WLAN") );
      ESP.restart();
    }
  }
  // Log.loop();
#if defined DNS
  if ( AccessPointMode ) {
    dnsServer.processNextRequest();
  }  
#endif
#if defined MQTT
  if ( !AccessPointMode ) {
    loopMQTT( currentMillis );
  }  
#endif  

  if (currentMillis > (PrevGetValue + Timeout)) {
    digitalWrite ( 2, clock_info);
    
    updateLCD();    

    if (clock_info == LOW) {
      clock_info = HIGH;
    } else {
      clock_info = LOW;
    }
    PrevGetValue = currentMillis;
  }

  trackHeap();
  delay(1);  // Zeit fuer den WLAN-Stack

  unsigned long loopMs = millis() - currentMillis;
  if (loopMs > loopMaxMs) loopMaxMs = loopMs;
}

void api_reboot()
{
  Serial.println ( F("Reboot over /api/reboot"));
  sendResult(true);
  delay(1000);
  ESP.restart();
}

// Grund des letzten Neustarts und WLAN-Zustand, ohne seriellen Adapter abrufbar
void api_diag()
{
  uint32_t freeHeap = ESP.getFreeHeap();  // vor der Umschaltung auf den zweiten Heap
  HeapSelectIram iram;
  const rst_info *ri = ESP.getResetInfoPtr();
  char epc[60];
  sprintf(epc, "\"exccause\":%u,\"epc1\":\"0x%08x\",", ri->exccause, ri->epc1);

  String Resp = F("{\"version\":\"") + String(buildversion) + "\",";
  Resp += F("\"mac\":\"") + WiFi.macAddress() + "\",";
  Resp += F("\"ssid\":\"") + JsonEscape(AccessPointMode ? String(ConfigWifi.networks[0].ssid) : WiFi.SSID()) + "\",";
  Resp += F("\"hx711\":") + String(HX711_OK) + ",";
  Resp += F("\"calibrationfactor\":") + String(ConfigApp.GewichtFaktor) + ",";
  Resp += F("\"loopmaxms\":") + String(loopMaxMs) + ",";
  loopMaxMs = 0;
  Resp += F("\"resetreason\":\"") + ESP.getResetReason() + "\",";
  Resp += epc;
  Resp += F("\"millis\":") + String(millis()) + ",";
  Resp += F("\"apmode\":") + String(AccessPointMode) + ",";
  Resp += F("\"wifistatus\":") + String(WiFi.status()) + ",";
  Resp += F("\"wififailstatus\":") + String(wifiFailStatus) + ",";
  Resp += F("\"wifitries\":[") + wifiTries + "],";
  Resp += F("\"rssi\":") + String(WiFi.RSSI()) + ",";
  Resp += F("\"ip\":\"") + WiFi.localIP().toString() + "\",";
  Resp += F("\"hostname\":\"") + deviceName() + F(".local\",");
  Resp += F("\"gateway\":\"") + WiFi.gatewayIP().toString() + "\",";
  Resp += F("\"mask\":\"") + WiFi.subnetMask().toString() + "\",";
  Resp += F("\"dns\":\"") + WiFi.dnsIP().toString() + "\",";
  Resp += F("\"dhcp\":") + String(wifi_station_dhcpc_status() == DHCP_STARTED) + ",";
  Resp += F("\"bssid\":\"") + WiFi.BSSIDstr() + "\",";
  Resp += F("\"channel\":") + String(WiFi.channel()) + ",";
  Resp += F("\"mqtt\":") + String(mqtt.connected()) + ",";
  Resp += F("\"freeheap\":") + String(freeHeap) + "}";

  sendJson(Resp);
}

// API Tara from scale================================================================
void api_tarafromcurrent()
{
  bool ok=false;
  
  if (HX711_OK && !DosingActive()) { 
    tariere = true;   
    ok = true;
  }
  sendResult(ok);
}

// API WAAGE =========================================================================
void api_waage()
{
  HeapSelectIram iram;
  String Resp=ScaleToJson();
  
  sendJson(Resp);
}

// API WIFI =========================================================================
void api_wifi()
{
  HeapSelectIram iram;
  String Resp=ConfigWifiToJson();
  
  sendJson(Resp);
}

// API CONFIG =========================================================================
void api_getconfig()
{
  HeapSelectIram iram;
  String Resp= F("{\"error\": \"missing or wrong parameter\" }");
  
  if (server.hasArg(F("item"))) { // http://<ip address>/getconfig.json?item=wifi    scale    dosis
    if (server.arg(F("item")) == "wifi") {
      Resp = ConfigWifiToJson();
    } else if (server.arg(F("item")) == "mqtt") {
      Resp = ConfigMqttToJson();
    } else if (server.arg(F("item")) == "scale") {
      Resp = ConfigAppToJson();
    }
  }  
  sendJson(Resp);
}

// LCD 20x4: nur geaenderte Zeilen schreiben, das spart I2C-Zeit und vermeidet Flackern
void lcdLine(byte row, String text) {
  if (!ConfigDisplay.lcdEnabled) return;
  text = utf8ToAscii(text);
  if (text.length() > LCD_COLS) text = text.substring(0, LCD_COLS);
  while (text.length() < LCD_COLS) text += " ";
  if (text == lcdLines[row]) return;
  lcdLines[row] = text;
  lcd.setCursor(0, row);
  lcd.print(text);
}

String lcdSpread(const String& left, const String& right) {
  String line = left;
  while (line.length() + right.length() < LCD_COLS) line += " ";
  return line + right;
}

String displayWeight(float grams) {
  return String(ToDisplayUnit(grams), ConfigApp.Kommas) + " " + String(UnitName());
}

// Technik nur wenn noetig: beim Start, im AP-Modus und bei Verbindungsverlust. Sonst "".
String lcdNotice() {
  if (AccessPointMode) {
    return (millis() / 3000) % 2 ? apIP.toString() : "WLAN " + String(ConfigWifi.APssid);
  }
  if (WiFi.status() != WL_CONNECTED) return "WLAN getrennt";
  if (millis() - wifiConnectedAt < LCD_IP_MS) {
    return (millis() / 3000) % 2 ? "IP " + WiFi.localIP().toString() : "WLAN " + WiFi.SSID();
  }
  return "";
}

String lcdDosingText() {
  switch (dosingState) {
    case DOSE_RUNNING:  return "Dosiert";
    case DOSE_SETTLING: return "Beruhigt sich";
    case DOSE_DONE:     return "Fertig";
    case DOSE_STOPPED:  return "Gestoppt";
    case DOSE_ERROR:    return doseError;
    default:            return "Bereit";
  }
}

// '#' = ruhig, sonst dreht sich ein Rad
String lcdStateSymbol() {
  static const char wheel[] = { '-', '/', '|', LCD_BACKSLASH };
  static byte wheelPos = 0;
  if (ScaleVal.Stable) return "#";
  wheelPos = (wheelPos + 1) % 4;
  return String(wheel[wheelPos]);
}

void updateLCD() {
  float net = ScaleVal.Weigth - ScaleVal.Tare;
  bool counting = ScaleVal.Mode == 1;
  bool fabric = ScaleVal.Mode == MODE_FABRIC;
  String modeName = counting ? "Zählen" : (ScaleVal.Mode == 2 ? "Dosieren" : "Waage");
  if (fabric) modeName = "Stoffballen";

  if (calZeroDone) modeName = "Kalibrieren";
  String state = HX711_OK ? lcdStateSymbol() : "";
  if (ScaleVal.Mode == 2 && !calZeroDone) {
    state = String(valveOpen ? "Ventil auf " : "Ventil zu ") + state;
  }
  lcdLine(0, lcdSpread(modeName, state));

  String processLine = "";
  if (!HX711_OK) {
    lcdLine(1, F("Waegezelle fehlt"));
    lcdLine(2, "");
  } else if (calZeroDone) {
    lcdLine(1, lcdSpread("", displayWeight(net)));
    lcdLine(2, F("Gewicht auflegen"));
    processLine = "und bestaetigen";
  } else if (fabric) {
    lcdLine(1, lcdSpread("Gewicht", String(net / 1000.0, ConfigApp.Kommas) + " kg"));
    lcdLine(2, lcdSpread("Menge", String(FabricMeters(net), 2) + " m"));
    processLine = lcdSpread("Kern " + String(ConfigFabric.coreWeight, 0) + " g",
                            String(ConfigFabric.gramsPerMeter, 0) + " g/m");
  } else if (ScaleVal.Mode == 2) {
    lcdLine(1, lcdSpread("Ist", displayWeight(dosingState == DOSE_IDLE ? net : DosedWeight(net))));
    lcdLine(2, lcdSpread("Soll", displayWeight(DosingTarget())));
    processLine = lcdDosingText();
  } else if (counting) {
    lcdLine(1, lcdSpread("", String(PieceCount(net)) + " Stk"));
    lcdLine(2, lcdSpread(displayWeight(net), String(ScaleVal.referenceWeight, 1) + " g/Stk"));
    processLine = "Tara " + displayWeight(ScaleVal.Tare);
  } else {
    lcdLine(1, lcdSpread("Netto", displayWeight(net)));
    lcdLine(2, lcdSpread("Brutto", displayWeight(ScaleVal.Weigth)));
    processLine = "Tara " + displayWeight(ScaleVal.Tare);
  }

  String notice = lcdNotice();
  lcdLine(3, notice != "" ? notice : processLine);
}

// Ersetzt die ganze Liste: count=2&ssid0=..&pwd0=..&old0=..&ssid1=..
// Ist pwdN leer, gilt das Passwort des bisherigen WLANs Nummer oldN. Ohne oldN ist das WLAN offen.
bool applyWifiList() {
  long count = server.arg(F("count")).toInt();
  if (count < 1 || count > WIFI_MAX) return false;
  TConfigWifi updated;
  for (long i = 0; i < count; i++) {
    String n = String(i);
    String pwd = server.arg(F("pwd") + n);
    if (pwd == "" && server.arg(F("old") + n) != "") {
      long old = server.arg(F("old") + n).toInt();
      if (old < 0 || old >= ConfigWifi.count) return false;
      pwd = ConfigWifi.networks[old].password;
    }
    if (!AddNetwork(updated, server.arg(F("ssid") + n).c_str(), pwd.c_str())) return false;
  }
  ConfigWifi = updated;
  return true;
}

// Aelterer Aufruf mit ssid und pwd: aendert das erste WLAN, leere Werte bleiben unveraendert
bool applyFirstWifi(const String& ssid, const String& pwd) {
  const TWifiNetwork& first = ConfigWifi.networks[0];
  TConfigWifi updated;
  if (!AddNetwork(updated, ssid != "" ? ssid.c_str() : first.ssid, pwd != "" ? pwd.c_str() : first.password)) return false;
  for (byte i = 1; i < ConfigWifi.count; i++) {
    AddNetwork(updated, ConfigWifi.networks[i].ssid, ConfigWifi.networks[i].password);
  }
  ConfigWifi = updated;
  return true;
}

// =========================================================================
void api_setconfig()  
{
  bool ok=false;
  bool dowrite=false;
  String newmode;

  // http://192.168.99.80/api/setconfig?var=Mode&mode=counting&commas=2&unit=1&taraonstart=true
  // http://192.168.99.80/api/setconfig?var=Mode&mode=counting&commas=3&unit=1000&taraonstart=false

  Serial.println ( F("api/setconfig ") + server.uri() );
  if (server.hasArg(F("var")))  // http://<ip address>/gewicht.php?tara=1
  {
    if (server.arg(F("var")) == "Mode") {
      newmode = server.arg(F("mode"));
      if (newmode != "" && newmode != ModeName()) DosingStop(ScaleVal.Weigth - ScaleVal.Tare);
      Serial.println ( F("NewMode:") + newmode );
      if (newmode == "normal") {
        Serial.println ( F("Mode is normal") );
        ScaleVal.Mode = 0;
        ConfigApp.ScaleMode = ScaleVal.Mode;
        ok = true;
        dowrite = true;
      } else if (newmode == "counting") {
        Serial.println ( F("Mode is countscale") );
        ScaleVal.Mode = 1;
        ConfigApp.ScaleMode = ScaleVal.Mode;
        ok = true;
        dowrite = true;
      } else if (newmode == "dosing") {
        Serial.println ( F("Mode is dosing") );
        ScaleVal.Mode = 2;
        ConfigApp.ScaleMode = ScaleVal.Mode;
        ok = true;
        dowrite = true;
      } else if (newmode == "fabric") {
        Serial.println ( F("Mode is fabric") );
        ScaleVal.Mode = MODE_FABRIC;
        ConfigApp.ScaleMode = ScaleVal.Mode;
        ok = true;
        dowrite = true;
      }
      String newunit = server.hasArg(F("units")) ? server.arg(F("units")) : server.arg(F("unit"));
      if (newunit != "") {
        ok = true;
        if (newunit == "1") {
          ConfigApp.Unit = 1;  // gramm
          dowrite = true;
        } else if (newunit == "1000") {
          ConfigApp.Unit = 2;  // kg
          dowrite = true;
        } else if (newunit == "0.001") {
          ConfigApp.Unit = 0;  // mg
          dowrite = true;
        }  
      }
      String newcommas = server.arg(F("commas"));
      if (newcommas != "") {
        ok = true;
        if (newcommas == "0") {
          ConfigApp.Kommas = 0;
          dowrite = true;
        } else if (newcommas == "1") {
          ConfigApp.Kommas = 1;
          dowrite = true;
        } else if (newcommas == "2" ) {
          ConfigApp.Kommas = 2;
          dowrite = true;
        } else if (newcommas == "3" ) {
          ConfigApp.Kommas = 3;
          dowrite = true;
        }  
      }
      if (server.hasArg(F("tare"))) {
        ScaleVal.Tare = server.arg(F("tare")).toFloat();
        ConfigApp.tareweigth = ScaleVal.Tare;
        dowrite = true;
      }
      if (server.hasArg(F("reference"))) {
        ScaleVal.referenceWeight = server.arg(F("reference")).toFloat();
        ConfigApp.referenceWeight = ScaleVal.referenceWeight;
        dowrite = true;
      }
      if (server.hasArg(F("lcd")) && !applyDisplayArg()) ok = false;
      if ((server.hasArg(F("coreweight")) || server.hasArg(F("gpm"))) && !applyFabricArgs()) ok = false;
      if (server.hasArg(F("dosetarget")) && !applyDosingArgs()) ok = false;
      String taraonstart=server.arg(F("taraonstart"));
      if (taraonstart != "") {
        if (taraonstart == "true") {
          ConfigApp.TareOnStart = true;
          dowrite = true;
        } else if (taraonstart == "false") {
          ConfigApp.TareOnStart = false;
          dowrite = true;
        }
      }
    } else if (server.arg(F("var")) == "ReferenceWeight") {
      ScaleVal.referenceWeight = String(server.arg(F("value"))).toFloat();
      ConfigApp.referenceWeight = ScaleVal.referenceWeight;
      dowrite=true;
      ok = true;
    } else if (server.arg(F("var")) == "MQTT") {
      String newServer = server.hasArg(F("server")) ? server.arg(F("server")) : String(ConfigMQTT.mqtt_server);
      String newTopic = server.hasArg(F("topic")) ? server.arg(F("topic")) : String(ConfigMQTT.topicRoot);
      String newClient = server.hasArg(F("clientid")) ? server.arg(F("clientid")) : String(ConfigMQTT.clientID);
      long newPort = server.hasArg(F("port")) ? server.arg(F("port")).toInt() : ConfigMQTT.MqttPort;
      if (newServer.length() < sizeof(ConfigMQTT.mqtt_server)
          && newTopic != "" && newTopic.length() < sizeof(ConfigMQTT.topicRoot)
          && newClient != "" && newClient.length() < sizeof(ConfigMQTT.clientID)
          && newPort >= 1 && newPort <= 65535) {
        strcpy ( ConfigMQTT.mqtt_server, newServer.c_str() );
        strcpy ( ConfigMQTT.topicRoot, newTopic.c_str() );
        strcpy ( ConfigMQTT.clientID, newClient.c_str() );
        ConfigMQTT.MqttPort = newPort;
        SaveConfig();
        applyMqttConfig();
        ok = true;
      }
    } else if (server.arg(F("var")) == "Display") {
      if (applyDisplayArg()) {
        dowrite = true;
        ok = true;
      }
    } else if (server.arg(F("var")) == "Dosing") {
      if (applyDosingArgs()) {
        dowrite = true;
        ok = true;
      }
    } else if (server.arg(F("var")) == "CoreFromScale") {
      float core = ScaleVal.Weigth - ScaleVal.Tare;
      if (ScaleVal.Stable && core > AUTOZERO_BAND_G) {  // darunter gilt die Waage als leer
        ConfigFabric.coreWeight = core;
        dowrite = true;
        ok = true;
      }
    } else if (server.arg(F("var")) == "Fabric") {
      if (applyFabricArgs()) {
        dowrite = true;
        ok = true;
      }
    } else if (server.arg(F("var")) == "ReferenceFromCount") {
      long pieces = server.arg(F("pieces")).toInt();
      if (pieces > 0) {
        ScaleVal.referenceWeight = (ScaleVal.Weigth - ScaleVal.Tare) / pieces;
        ConfigApp.referenceWeight = ScaleVal.referenceWeight;
        dowrite=true;
        ok = true;
      }
    } else if (server.arg(F("var")) == "Tare") {
      ScaleVal.Tare = String(server.arg(F("value"))).toFloat();
      ConfigApp.tareweigth = ScaleVal.Tare;
      Serial.println ( F("Tare:") + String(ConfigApp.tareweigth));
      dowrite=true;
      ok = true;
    } else if (server.arg(F("var")) == "WLAN") {
      ok = server.hasArg(F("count")) ? applyWifiList()
                                  : applyFirstWifi(stripQuotes(server.arg(F("ssid"))), stripQuotes(server.arg(F("pwd"))));
      dowrite = ok;
    }
    if ( dowrite ) {
      ok = SaveConfig() && ok;
    }
    
  }
  sendResult(ok);
  
}  


// Werte koennen von aelteren Clients in Anfuehrungszeichen kommen
String stripQuotes(String s) {
  if (s.length() >= 2 && s[0] == '"' && s[s.length() - 1] == '"') {
    return s.substring(1, s.length() - 1);
  }
  return s;
}

// Hilfsfunktion: Wandelt Umlaute für das LCD um
String utf8ToAscii(String s) {
  s.replace("ä", "ae");
  s.replace("ö", "oe");
  s.replace("ü", "ue");
  s.replace("Ä", "Ae");
  s.replace("Ö", "Oe");
  s.replace("Ü", "Ue");
  s.replace("ß", "ss");
  return s;
}