
#include <Arduino.h>
#include "global.h"
#include "settings.h"
#include "mqtt.h"
#include "dosing.h"
#include "xtime.h"
#include "waage.h"
#include "heap.h"

static void sendNTPpacket(IPAddress &address);

// MQTT Support

String StrGetCurrentTime( time_t xP)
{
    char TimeStrBuf[60];
    // sprintf(TimeStrBuf,"%04d-%02d-%2dT%02d:%02d:%02d+01:00",year(xP),month(xP),day(xP), hour(xP), minute(xP), second(xP));
    sprintf(TimeStrBuf,"%02d:%02d:%02d",hour(xP), minute(xP), second(xP));
    return String(TimeStrBuf);
}


void setupMQTT()
{
   mqtt.setServer( ConfigMQTT.mqtt_server, ConfigMQTT.MqttPort );
   mqtt.setBufferSize(512);
   mqtt.setCallback(callback);
   mqtt.setSocketTimeout(MQTT_SOCKET_TIMEOUT_S);
   espClient.setTimeout(MQTT_CONNECT_TIMEOUT_MS);
}

void callback(char* topic, byte* payload, unsigned int length) 
{
  unsigned int i = 0;
  // uint8_t result;
  
  for (i = 0; i < length; i++) {        // each char to upper
    payload[i] = toupper(payload[i]);
  }
  payload[length] = '\0';               // Null terminator used to terminate the char array
  
  String message = (char*)payload;

  char expectedTopic[60];
  char json[60];

  sprintf(expectedTopic, "%s/write/getSettings", ConfigMQTT.topicRoot);
  if (strcmp(expectedTopic, topic) == 0) {
    if (strcmp((char *)payload, "ON") == 0) {
      settingson = 0;
    }
  }

  sprintf(expectedTopic, "%s/write/setEnable", ConfigMQTT.topicRoot);
  if (strcmp(expectedTopic, topic) == 0) {
    sprintf(json, "{ \"enable\":%d}", 1);
    sprintf(topic, "%s/settings", ConfigMQTT.topicRoot);
    mqtt.publish(topic, json);
  }
}

// MQTT reconnect logic
void reconnect() {
  if ( strcmp (ConfigMQTT.mqtt_server, "") != 0) {
   if (!mqtt.connected()) {
    Serial.print(F("Attempting MQTT connection..."));
    byte mac[6];                     // the MAC address of your Wifi shield
    WiFi.macAddress(mac);
    sprintf(newclientid, "%s-%02x%02x%02x", ConfigMQTT.clientID, mac[3], mac[4], mac[5]);
    Serial.print(F("Client ID: "));
    Serial.println(newclientid);

    char topic[80];
    sprintf(topic, "%s/%s", ConfigMQTT.topicRoot, "connection");
    if (mqtt.connect(newclientid, "", "", topic, 1, true, "offline")) { //last will
      Serial.println(F("connected"));
      mqtt.publish(topic, "online", true);
      sprintf(topic, "%s/write/#", ConfigMQTT.topicRoot);
      mqtt.subscribe(topic);
    } else {
      Serial.print(F("failed, rc="));
      Serial.print(mqtt.state());
      Serial.println(F(" try again later"));
      delay(1);
    }
   } 
  }
}

void loopMQTT( unsigned long mil ) {
  
  if ( strcmp (ConfigMQTT.mqtt_server,"") != 0) {
    if (!DosingActive() && !mqtt.connected() && (lastMQTTCheck == 0 || mil - lastMQTTCheck >= MQTT_RETRY_MS)) {
      Serial.println ( F("Try reconnect MQTT-Server") );
      reconnect();
      lastMQTTCheck = millis();
    }
    if (mqtt.connected()) {
      mqtt.loop();
      if (mil - lastMQTTSend >= SendTimerLoop) {
        lastMQTTSend = mil;
        publishWeight();
      }
    }  
  }
}

String formatUptime(long totalSeconds) {
  char buffer[80];

  // long days = totalSeconds / (24 * 3600);
  // totalSeconds %= (24 * 3600);
  long hours = totalSeconds / 3600;
  totalSeconds %= 3600;
  long minutes = totalSeconds / 60;
  long seconds = totalSeconds % 60;

  sprintf(buffer, "%02ld:%02ld:%02ld", hours, minutes, seconds);

  return String(buffer);
}

String ScaleToJson()
{
  float net = ScaleVal.Weigth - ScaleVal.Tare;
  ScaleVal.Count = ScaleVal.Mode == 1 ? PieceCount(net) : 0;

  String Res="{";
  Res += F("\"isready\":") + String( ScaleVal.IsReady ) + ",";
  Res += F("\"stable\":") + String( ScaleVal.Stable ? "true" : "false" ) + ",";
  Res += F("\"scale\":") + String( ScaleVal.Scale ) + ",";
  Res += F("\"uptime\":") + String("\"") + formatUptime( uptime ) + "\",";
  Res += F("\"offset\":") + String( ScaleVal.Offset ) + ",";
  Res += F("\"weight\":") + String( ScaleVal.Weigth ) + ",";
  Res += F("\"net\":") + String( net ) + ",";
  Res += F("\"count\":") + String( ScaleVal.Count ) + ",";
  Res += F("\"mode\":") + String( ScaleVal.Mode ) + ",";
  Res += F("\"tare\":") + String( ScaleVal.Tare ) + ",";
  Res += F("\"referenceWeight\":") + String( ScaleVal.referenceWeight ) + ",";
  Res += F("\"dosestate\":\"") + String( DosingStateName() ) + "\",";
  Res += F("\"dosetarget\":") + String( DosingTarget() ) + ",";
  Res += F("\"dosed\":") + String( DosedWeight(net) ) + ",";
  Res += F("\"doserate\":") + String( doseRate ) + ",";
  Res += F("\"valve\":") + String( valveOpen ? "true" : "false" ) + ",";
  Res += F("\"doseerror\":\"") + String( doseError ) + "\",";
  Res += F("\"coreweight\":") + String( ConfigFabric.coreWeight ) + ",";
  Res += F("\"gpm\":") + String( ConfigFabric.gramsPerMeter ) + ",";
  Res += F("\"fabricweight\":") + String( FabricWeight(net) ) + ",";
  Res += F("\"meters\":") + String( FabricMeters(net) ) + ",";
  Res += F("\"unit\":\"g\",");
  Res += F("\"displayunit\":\"") + String( UnitName() ) + "\",";
  Res += F("\"decimals\":") + String( ConfigApp.Kommas ) + ",";
  Res += F("\"time\":\"") + StrGetCurrentTime(now()) + "\"" ;
  Res += "}";
  return Res;  
}

String JsonEscape(String s)
{
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  return s;
}

String ConfigWifiToJson()
{
  String Res="{";
  Res += F("\"ssid\":\"") + JsonEscape(ConfigWifi.networks[0].ssid) + "\",";
  Res += F("\"max\":") + String(WIFI_MAX) + F(",\"networks\":[");
  for (byte i = 0; i < ConfigWifi.count; i++) {
    if (i > 0) Res += ",";
    Res += "\"" + JsonEscape(ConfigWifi.networks[i].ssid) + "\"";
  }
  Res += "]";
  Res += "}";
  return Res;
}

String ConfigMqttToJson()
{
  String Res="{";
  Res += F("\"server\":\"") + JsonEscape(ConfigMQTT.mqtt_server) + "\",";
  Res += F("\"port\":") + String(ConfigMQTT.MqttPort) + ",";
  Res += F("\"topic\":\"") + JsonEscape(ConfigMQTT.topicRoot) + "\",";
  Res += F("\"clientid\":\"") + JsonEscape(ConfigMQTT.clientID) + "\",";
  Res += F("\"connected\":") + String(mqtt.connected() ? "true" : "false");
  Res += "}";
  return Res;
}

// Neue Zugangsdaten sofort verwenden, ohne Neustart
void applyMqttConfig()
{
  mqtt.disconnect();
  mqtt.setServer( ConfigMQTT.mqtt_server, ConfigMQTT.MqttPort );
  lastMQTTCheck = 0;
}

String ConfigAppToJson()
{
  String Res="{";
  Res += F("\"scalemode\":") + String(ConfigApp.ScaleMode) + ",";  
  Res += F("\"modename\":\"") + String(ModeName()) + "\",";  
  Res += F("\"unitname\":\"") + String(UnitName()) + "\",";  
  Res += F("\"weigthfactor\":") + String(ConfigApp.GewichtFaktor) + ",";  
  Res += F("\"tareonstart\":") + String(ConfigApp.TareOnStart) + ",";  
  Res += F("\"tareweigth\":") + String(ConfigApp.tareweigth) + ",";  
  Res += F("\"referenceweight\":") + String(ConfigApp.referenceWeight) + ",";  
  Res += F("\"coreweight\":") + String(ConfigFabric.coreWeight) + ",";  
  Res += F("\"gpm\":") + String(ConfigFabric.gramsPerMeter) + ",";  
  Res += F("\"units\":") + String(ConfigApp.Unit) + ",";  
  Res += F("\"commas\":") + String(ConfigApp.Kommas) + ",";  
  Res += F("\"lcd\":") + String(ConfigDisplay.lcdEnabled ? "true" : "false") + ",";  
  Res += F("\"dosetarget\":") + String(ConfigDosing.target) + ",";  
  Res += F("\"doseoverrun\":") + String(ConfigDosing.overrun) + ",";  
  Res += F("\"dosetimeout\":") + String(ConfigDosing.timeoutSeconds) + ",";  
  Res += F("\"valvems\":") + String(ConfigDosing.valveMs) + ",";  
  Res += F("\"valveactivehigh\":") + String(ConfigDosing.valveActiveHigh ? "true" : "false");  
  Res += "}";
  return Res;
}

// Nur die Prozessdaten des aktiven Modus. Die Technikwerte stehen in /api/scale und /api/diag.
String MqttProcessJson()
{
  float net = ScaleVal.Weigth - ScaleVal.Tare;

  String Res = F("{\"mode\":\"") + String(ModeName()) + "\",";
  Res += F("\"stable\":") + String(ScaleVal.Stable ? "true" : "false") + ",";
  Res += F("\"net\":") + String(net) + ",";

  if (ScaleVal.Mode == MODE_FABRIC) {
    Res += F("\"fabricweight\":") + String(FabricWeight(net)) + ",";
    Res += F("\"meters\":") + String(FabricMeters(net)) + ",";
    Res += F("\"coreweight\":") + String(ConfigFabric.coreWeight) + ",";
    Res += F("\"gpm\":") + String(ConfigFabric.gramsPerMeter) + ",";
  } else if (ScaleVal.Mode == 1) {
    Res += F("\"count\":") + String(PieceCount(net)) + ",";
    Res += F("\"referenceWeight\":") + String(ScaleVal.referenceWeight) + ",";
    Res += F("\"tare\":") + String(ScaleVal.Tare) + ",";
  } else if (ScaleVal.Mode == 2) {
    Res += F("\"tare\":") + String(ScaleVal.Tare) + ",";
    Res += F("\"dosestate\":\"") + String(DosingStateName()) + "\",";
    Res += F("\"dosetarget\":") + String(DosingTarget()) + ",";
    Res += F("\"dosed\":") + String(DosedWeight(net)) + ",";
    Res += F("\"doserate\":") + String(doseRate) + ",";
    Res += F("\"valve\":") + String(valveOpen ? "true" : "false") + ",";
  } else {
    Res += F("\"weight\":") + String(ScaleVal.Weigth) + ",";
    Res += F("\"tare\":") + String(ScaleVal.Tare) + ",";
  }

  Res += F("\"unit\":\"g\",");
  Res += F("\"time\":\"") + StrGetCurrentTime(now()) + "\"}";
  return Res;
}

// Nur aus loop() aufrufen: WiFiClient darf nicht aus einem os_timer (SYS-Kontext) senden
void publishWeight()
{
  HeapSelectIram iram;
  if (mqtt.connected()) {
    char topic[80];
    
    String Res = "{";
    Res += "\"" + String(newclientid)+"\":";
    Res += MqttProcessJson();
    Res += '}';
    
    sprintf(topic, "%s/%s", ConfigMQTT.topicRoot, "weight");
    mqtt.publish(topic, Res.c_str());
  }
}   
  
/*-------- NTP code ----------*/

const int NTP_PACKET_SIZE = 48; // NTP time is in the first 48 bytes of message
byte packetBuffer[NTP_PACKET_SIZE]; //buffer to hold incoming & outgoing packets

time_t getNtpTime()
{
  IPAddress ntpServerIP; // NTP server's ip address

  while (Udp.parsePacket() > 0) ; // discard any previously received packets

  // get a random server from the pool
  WiFi.hostByName(ntpServerName, ntpServerIP);

  Serial.print(ntpServerName);
  Serial.print(F(": "));
  Serial.println(ntpServerIP);

  sendNTPpacket(ntpServerIP);
  uint32_t beginWait = millis();
  while (millis() - beginWait < 1500) {
    int size = Udp.parsePacket();
    if (size >= NTP_PACKET_SIZE) {
      Serial.println(F("Receive NTP Response"));
      Udp.read(packetBuffer, NTP_PACKET_SIZE);  // read packet into the buffer
      unsigned long secsSince1900;
      // convert four bytes starting at location 40 to a long integer
      secsSince1900 =  (unsigned long)packetBuffer[40] << 24;
      secsSince1900 |= (unsigned long)packetBuffer[41] << 16;
      secsSince1900 |= (unsigned long)packetBuffer[42] << 8;
      secsSince1900 |= (unsigned long)packetBuffer[43];
      return secsSince1900 - 2208988800UL + timeZone * SECS_PER_HOUR;
    }
  }
  Serial.println(F("No NTP Response :-("));
  return 0; // return 0 if unable to get the time
}

// send an NTP request to the time server at the given address
static void sendNTPpacket(IPAddress &address)
{
  // set all bytes in the buffer to 0
  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  // Initialize values needed to form NTP request
  // (see URL above for details on the packets)
  packetBuffer[0] = 0b11100011;   // LI, Version, Mode
  packetBuffer[1] = 0;     // Stratum, or type of clock
  packetBuffer[2] = 6;     // Polling Interval
  packetBuffer[3] = 0xEC;  // Peer Clock Precision
  // 8 bytes of zero for Root Delay & Root Dispersion
  packetBuffer[12] = 49;
  packetBuffer[13] = 0x4E;
  packetBuffer[14] = 49;
  packetBuffer[15] = 52;
  // all NTP fields have been given values, now
  // you can send a packet requesting a timestamp:
  Udp.beginPacket(address, 123); //NTP requests are to port 123
  Udp.write(packetBuffer, NTP_PACKET_SIZE);
  Udp.endPacket();
}
