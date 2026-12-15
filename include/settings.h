#ifndef settings_h
#define settings_h

#include <ArduinoJson.h>
#include <LittleFS.h>
#include "global.h"
#include "heap.h"

struct TWifiNetwork
{
  char ssid[33] = "";
  char password[65] = "";               // Leer: offenes WLAN
};

const byte WIFI_MAX = 5;

struct TConfigWifi
{
  TWifiNetwork networks[WIFI_MAX];      // in dieser Reihenfolge werden sie probiert
  byte count = 0;                       // 0: Waage startet als Access Point
  char APssid[30] = "CONFIGWEB";        // AP Wifi SSID
  char APpassword[25] = "12345678";     // AP Wifi password
};

inline TConfigWifi ConfigWifi;

struct TConfigMqtt
{
  char mqtt_server[64] = "";            // Leer: MQTT aus
  char clientID[25] = "webscale";       // MQTT client ID, die MAC wird angehaengt
  char topicRoot[30] = "webwaage";      // MQTT root topic, ohne / am Ende
  uint16_t MqttPort = 1883;
};

inline TConfigMqtt ConfigMQTT;

struct TConfigApp
{
  int ScaleMode=1;  // 0=Normale Waage, 1=Zählwaage, 2=Dosierwaage, 3=Stoffballen
  double GewichtFaktor=44;
  bool TareOnStart=false;
  float tareweigth=0.0;
  float referenceWeight=15.0;
  int Unit=1;  // mg=0 g=1 kg=2
  int Kommas=2; // Kommastellen
  int Offset=100; // Nullpunkt
};

inline TConfigApp ConfigApp;

struct TConfigFabric
{
  float coreWeight = 180.0;     // Wickelkern in g
  float gramsPerMeter = 160.0;  // Stoffgewicht in g/m
};

inline TConfigFabric ConfigFabric;

struct TConfigDisplay
{
  bool lcdEnabled = true;
};

inline TConfigDisplay ConfigDisplay;

struct TConfigDosing
{
  float target = 100.0;         // Sollmenge in g
  float overrun = 0.0;          // Nachlauf in g: so viel frueher schliesst das Ventil
  unsigned int timeoutSeconds = 60;
  unsigned int valveMs = 50;    // Schaltzeit des Ventils
  bool valveActiveHigh = true;  // true: Ventil oeffnet bei HIGH
};

inline TConfigDosing ConfigDosing;

// Haengt ein WLAN an. false: Name leer, schon vorhanden, Werte zu lang oder Liste voll
inline bool AddNetwork(TConfigWifi& config, const char* ssid, const char* password)
{
  if (config.count >= WIFI_MAX || ssid[0] == '\0') return false;
  if (strlen(ssid) >= sizeof(TWifiNetwork::ssid) || strlen(password) >= sizeof(TWifiNetwork::password)) return false;
  for (byte i = 0; i < config.count; i++) {
    if (strcmp(config.networks[i].ssid, ssid) == 0) return false;
  }
  strcpy(config.networks[config.count].ssid, ssid);
  strcpy(config.networks[config.count].password, password);
  config.count++;
  return true;
}

const char CONFIG_PATH[] = "/config.json";
const char CONFIG_TMP_PATH[] = "/config.tmp";

// Fehlende Werte behalten den Standard, eine frische config.json braucht nur "wifi"
inline void LoadConfig()
{
  HeapSelectIram iram;
  File file = LittleFS.open(CONFIG_PATH, "r");
  if (!file) {
    Serial.println(F("No config.json, using defaults"));
    return;
  }
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  if (error) {
    Serial.println(F("config.json invalid: ") + String(error.c_str()));
    return;
  }

  JsonObjectConst wifi = doc[F("wifi")];
  ConfigWifi.count = 0;
  for (JsonObjectConst network : wifi[F("networks")].as<JsonArrayConst>()) {
    AddNetwork(ConfigWifi, network[F("ssid")] | "", network[F("password")] | "");
  }
  // Aeltere config.json mit nur einem WLAN
  if (ConfigWifi.count == 0) AddNetwork(ConfigWifi, wifi[F("ssid")] | "", wifi[F("password")] | "");

  JsonObjectConst mqtt = doc[F("mqtt")];
  strlcpy(ConfigMQTT.mqtt_server, mqtt[F("server")] | ConfigMQTT.mqtt_server, sizeof(ConfigMQTT.mqtt_server));
  strlcpy(ConfigMQTT.clientID, mqtt[F("clientid")] | ConfigMQTT.clientID, sizeof(ConfigMQTT.clientID));
  strlcpy(ConfigMQTT.topicRoot, mqtt[F("topic")] | ConfigMQTT.topicRoot, sizeof(ConfigMQTT.topicRoot));
  ConfigMQTT.MqttPort = mqtt[F("port")] | ConfigMQTT.MqttPort;

  JsonObjectConst scale = doc[F("scale")];
  ConfigApp.ScaleMode = scale[F("mode")] | ConfigApp.ScaleMode;
  ConfigApp.GewichtFaktor = scale[F("factor")] | ConfigApp.GewichtFaktor;
  ConfigApp.TareOnStart = scale[F("tareonstart")] | ConfigApp.TareOnStart;
  ConfigApp.tareweigth = scale[F("tare")] | ConfigApp.tareweigth;
  ConfigApp.referenceWeight = scale[F("reference")] | ConfigApp.referenceWeight;
  ConfigApp.Unit = scale[F("unit")] | ConfigApp.Unit;
  ConfigApp.Kommas = scale[F("decimals")] | ConfigApp.Kommas;
  ConfigApp.Offset = scale[F("offset")] | ConfigApp.Offset;

  JsonObjectConst fabric = doc[F("fabric")];
  ConfigFabric.coreWeight = fabric[F("coreweight")] | ConfigFabric.coreWeight;
  ConfigFabric.gramsPerMeter = fabric[F("gpm")] | ConfigFabric.gramsPerMeter;

  ConfigDisplay.lcdEnabled = doc[F("display")][F("lcd")] | ConfigDisplay.lcdEnabled;

  JsonObjectConst dosing = doc[F("dosing")];
  ConfigDosing.target = dosing[F("target")] | ConfigDosing.target;
  ConfigDosing.overrun = dosing[F("overrun")] | ConfigDosing.overrun;
  ConfigDosing.timeoutSeconds = dosing[F("timeout")] | ConfigDosing.timeoutSeconds;
  ConfigDosing.valveMs = dosing[F("valvems")] | ConfigDosing.valveMs;
  ConfigDosing.valveActiveHigh = dosing[F("valveactivehigh")] | ConfigDosing.valveActiveHigh;
}

// Erst in eine Temp-Datei schreiben, damit ein Stromausfall die Konfiguration nicht zerstoert
inline bool WriteConfigFile(const JsonDocument& doc)
{
  File file = LittleFS.open(CONFIG_TMP_PATH, "w");
  if (!file) return false;
  size_t written = serializeJson(doc, file);
  file.close();
  if (written == 0) return false;
  LittleFS.remove(CONFIG_PATH);
  return LittleFS.rename(CONFIG_TMP_PATH, CONFIG_PATH);
}

inline void AddWifiConfig(JsonDocument& doc)
{
  JsonArray networks = doc[F("wifi")][F("networks")].to<JsonArray>();
  for (byte i = 0; i < ConfigWifi.count; i++) {
    JsonObject network = networks.add<JsonObject>();
    network[F("ssid")] = ConfigWifi.networks[i].ssid;
    network[F("password")] = ConfigWifi.networks[i].password;
  }
}

inline void BuildConfig(JsonDocument& doc)
{
  AddWifiConfig(doc);

  doc[F("mqtt")][F("server")] = ConfigMQTT.mqtt_server;
  doc[F("mqtt")][F("clientid")] = ConfigMQTT.clientID;
  doc[F("mqtt")][F("topic")] = ConfigMQTT.topicRoot;
  doc[F("mqtt")][F("port")] = ConfigMQTT.MqttPort;

  doc[F("scale")][F("mode")] = ConfigApp.ScaleMode;
  doc[F("scale")][F("factor")] = ConfigApp.GewichtFaktor;
  doc[F("scale")][F("tareonstart")] = ConfigApp.TareOnStart;
  doc[F("scale")][F("tare")] = ConfigApp.tareweigth;
  doc[F("scale")][F("reference")] = ConfigApp.referenceWeight;
  doc[F("scale")][F("unit")] = ConfigApp.Unit;
  doc[F("scale")][F("decimals")] = ConfigApp.Kommas;
  doc[F("scale")][F("offset")] = ConfigApp.Offset;

  doc[F("fabric")][F("coreweight")] = ConfigFabric.coreWeight;
  doc[F("fabric")][F("gpm")] = ConfigFabric.gramsPerMeter;

  doc[F("display")][F("lcd")] = ConfigDisplay.lcdEnabled;

  doc[F("dosing")][F("target")] = ConfigDosing.target;
  doc[F("dosing")][F("overrun")] = ConfigDosing.overrun;
  doc[F("dosing")][F("timeout")] = ConfigDosing.timeoutSeconds;
  doc[F("dosing")][F("valvems")] = ConfigDosing.valveMs;
  doc[F("dosing")][F("valveactivehigh")] = ConfigDosing.valveActiveHigh;
}

inline bool SaveConfig()
{
  HeapSelectIram iram;
  JsonDocument doc;
  BuildConfig(doc);
  return WriteConfigFile(doc);
}

// LittleFS leeren, danach steht in config.json nur noch die WLAN-Liste
inline bool FactoryReset()
{
  if (!LittleFS.format() || !LittleFS.begin()) return false;
  JsonDocument doc;
  AddWifiConfig(doc);
  return WriteConfigFile(doc);
}

#endif
