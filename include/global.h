#ifndef globals_h
#define globals_h

#include <ESP8266WiFi.h>          
#include <ESP8266WebServer.h>   
#include <PubSubClient.h>       

#include <HX711.h>
#include <WiFiUdp.h>

// #define DNS

// Version kommt aus platformio.ini ([common] version)
#ifndef WEBSCALE_VERSION
#error "WEBSCALE_VERSION fehlt: build_flags in platformio.ini"
#endif
#define VERSION_STR_(v) #v
#define VERSION_STR(v) VERSION_STR_(v)
const char buildversion[12]=VERSION_STR(WEBSCALE_VERSION);

/* PINS Definition ---------------------------------------------- --- */
/* Waage H1 */
const int H1_LOADCELL_DOUT_PIN = 4;     // Waage DOUT
const int H1_LOADCELL_SCK_PIN = 5;      // Waage SCK
const int CLOCK_PIN = 2;
// FPSTR() zum Lesen: liegt im Flash
static const char HttpUpdateBinary[] PROGMEM = "http://www.pv2car.com/update/waage/esp12e/firmware.bin";
const char* const newHostname = "webscale";

// Waagenvariable --------------------------------------------------- */
inline float   reading    = 0.0;
inline boolean tariere    = false;
inline boolean HX711_OK   = false;

// AP-Mode Setup ---------------------------------------------------- */
inline boolean AccessPointMode = false; 

void handleFwUpdate();

inline IPAddress apIP(192, 168, 4, 30);

#if defined DNS
#include <DNSServer.h>
const byte DNS_PORT = 53;
inline DNSServer dnsServer;
#endif

// Globale Instanzen ------------------------------------------------ */
inline ESP8266WebServer server(80);
inline HX711 scale;




#endif
