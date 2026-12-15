// Systeminformation (/api/sysinfo), Aufbau und Schluessel wie in boxheatercontrol.
// Keine Zugangsdaten (WLAN-Passwoerter) ausgeben.
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "global.h"
#include "heap.h"
#include "mqtt.h"
#include "settings.h"
#include "xtime.h"

void sendJson(const String& json);
String deviceName();
const char* ModeName();

static String uptimeText(uint32_t seconds) {
  char text[32];
  snprintf(text, sizeof(text), "%u Tage %02u:%02u:%02u", (unsigned)(seconds / 86400),
           (unsigned)(seconds / 3600 % 24), (unsigned)(seconds / 60 % 60), (unsigned)(seconds % 60));
  return text;
}

static String timeText() {
  if (timeStatus() == timeNotSet) return "";
  time_t t = now();
  char text[32];
  snprintf(text, sizeof(text), "%02d.%02d.%04d %02d:%02d:%02d", day(t), month(t), year(t), hour(t), minute(t), second(t));
  return text;
}

void api_sysinfo() {
  trackHeap();
  uint32_t freeHeap = ESP.getFreeHeap();
  uint32_t maxBlock = ESP.getMaxFreeBlockSize();
  uint8_t fragmentation = ESP.getHeapFragmentation();

  HeapSelectIram iram;  // ab hier zaehlt ESP.getFreeHeap() den zweiten Heap, falls vorhanden
  JsonDocument doc;

  JsonObject hw = doc[F("Hardware")].to<JsonObject>();
  hw[F("Software Ver")] = buildversion;
  hw[F("BuildDate")] = __DATE__ " " __TIME__;
  hw[F("Platform")] = F("ESP8266");
  hw[F("Core Ver")] = ESP.getCoreVersion();
  hw[F("SDK Ver")] = String(ESP.getSdkVersion());
  hw[F("ChipID")] = String(ESP.getChipId(), HEX);
  hw[F("FlashChipID")] = String(ESP.getFlashChipId(), HEX);
  hw[F("FlashChipSize")] = ESP.getFlashChipSize();
  hw[F("FlashChipRealSize")] = ESP.getFlashChipRealSize();
  hw[F("FlashChipSpeed")] = ESP.getFlashChipSpeed();
  hw[F("FlashMode")] = (int)ESP.getFlashChipMode();   // 0=QIO, 1=QOUT, 2=DIO, 3=DOUT
  hw[F("CpuFreqMHz")] = ESP.getCpuFreqMHz();
  hw[F("FreeHeap")] = freeHeap;
  hw[F("MinFreeHeap")] = minFreeHeap;
  hw[F("MaxFreeBlockSize")] = maxBlock;
  hw[F("HeapFragmentation")] = fragmentation;
#ifdef UMM_HEAP_IRAM
  hw[F("IramFreeHeap")] = ESP.getFreeHeap();
#endif
  hw[F("SketchSize")] = ESP.getSketchSize();
  hw[F("FreeSketchSpace")] = ESP.getFreeSketchSpace();
  hw[F("ResetReason")] = ESP.getResetReason();
  hw[F("ResetInfo")] = ESP.getResetInfo();

  JsonObject fsInfo = doc[F("FileSystem")].to<JsonObject>();
  FSInfo info;
  if (LittleFS.info(info)) {
    fsInfo[F("TotalBytes")] = info.totalBytes;
    fsInfo[F("UsedBytes")] = info.usedBytes;
    fsInfo[F("BlockSize")] = info.blockSize;
    fsInfo[F("PageSize")] = info.pageSize;
  } else {
    fsInfo[F("Error")] = F("Dateisystem-Info nicht lesbar");
  }

  JsonObject net = doc[F("Network")].to<JsonObject>();
  net[F("Hostname")] = deviceName() + ".local";
  net[F("AccessPoint")] = AccessPointMode;
  net[F("SSID")] = AccessPointMode ? String(ConfigWifi.APssid) : WiFi.SSID();
  if (!AccessPointMode) {
    net[F("BSSID")] = WiFi.BSSIDstr();
    net[F("RSSI")] = WiFi.RSSI();
  }
  net[F("Channel")] = WiFi.channel();
  net[F("IP")] = (AccessPointMode ? WiFi.softAPIP() : WiFi.localIP()).toString();
  if (!AccessPointMode) {
    net[F("Gateway")] = WiFi.gatewayIP().toString();
    net[F("Subnet")] = WiFi.subnetMask().toString();
    net[F("DNS")] = WiFi.dnsIP().toString();
  }
  net[F("MAC")] = WiFi.macAddress();
  net[F("PhyMode")] = (int)WiFi.getPhyMode();         // 1=B, 2=G, 3=N

  JsonObject fun = doc[F("Funktion")].to<JsonObject>();
  fun[F("Function")] = ModeName();
  fun[F("LoadCell")] = (bool)HX711_OK;
  fun[F("CalibrationFactor")] = ConfigApp.GewichtFaktor;
  fun[F("Offset")] = scale.get_offset();
  fun[F("Lcd")] = ConfigDisplay.lcdEnabled;

  JsonObject mq = doc[F("MQTT")].to<JsonObject>();
  mq[F("Server")] = ConfigMQTT.mqtt_server[0] == '\0' ? "aus" : ConfigMQTT.mqtt_server;
  mq[F("Port")] = ConfigMQTT.MqttPort;
  mq[F("Topic")] = ConfigMQTT.topicRoot;
  mq[F("Connected")] = (bool)mqtt.connected();

  doc[F("Update")][F("FirmwareURL")] = FPSTR(HttpUpdateBinary);

  uint32_t seconds = micros64() / 1000000;         // millis() laeuft nach 49 Tagen ueber
  doc[F("Uptime")] = uptimeText(seconds);
  doc[F("UptimeS")] = seconds;
  doc[F("Time")] = timeText();

  String out;
  serializeJson(doc, out);
  sendJson(out);
}
