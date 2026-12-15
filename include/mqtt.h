#ifndef mqtt_h
#define mqtt_h

#define MQTT

#include <PubSubClient.h> 
#include <ESP8266WiFi.h>
#include <TimeLib.h>
#include <WiFiUdp.h>

inline WiFiClient espClient;
inline PubSubClient mqtt( espClient );
// String message;
inline bool settingson=false;
inline char newclientid[80];
// Ein nicht erreichbarer Broker darf loop() nicht blockieren (Webserver, OTA)
const unsigned long MQTT_RETRY_MS = 30000;
const int MQTT_CONNECT_TIMEOUT_MS = 1000;
const uint16_t MQTT_SOCKET_TIMEOUT_S = 2;
inline unsigned long lastMQTTCheck;
inline unsigned long lastMQTTSend;
inline int SendTimerLoop = 500;  // Timer Loop MQTT Send

String StrGetCurrentTime( time_t xP);
void setupMQTT();
void reconnect();
void loopMQTT( unsigned long mil );
void callback(char* topic, byte* payload, unsigned int length);
void publishWeight();

String ScaleToJson();
String ConfigWifiToJson();
String ConfigMqttToJson();
String JsonEscape(String s);
void applyMqttConfig();
String ConfigAppToJson();

time_t getNtpTime();
inline WiFiUDP Udp;
inline unsigned int localPort = 8888;  // local port to listen for UDP packets

struct TScaleValue
{
  bool IsReady=false;
  bool Stable=false;
  float Scale=1.0;
  long Offset=0;
  float Weigth=0.0;
  int LockVal=0;
  int Count=0;
  float Tare=0.0;
  float referenceWeight=0.0;
  int Mode=0;  // Mode 0 ist normalwaage, Mode 1 = Zählwaage
};

inline TScaleValue ScaleVal;


#endif
