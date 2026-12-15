#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266httpUpdate.h>

#include "global.h"
#include "waage.h"

void update_started() {
  Serial.println("CALLBACK:  HTTP update process started");
}

void update_finished() {
  Serial.println("CALLBACK:  HTTP update process finished");
  ESP.restart();
}

void update_progress(int cur, int total) {
  Serial.printf("CALLBACK:  HTTP update process at %d of %d bytes...\n", cur, total);
}

void update_error(int err) {
  Serial.printf("CALLBACK:  HTTP update fatal error code %d\n", err);
}

void handleFwUpdate() 
{
  char ErrMsg[150];
  char UpUrl[100];
  WiFiClient client;

  ESPhttpUpdate.onStart(update_started);
  ESPhttpUpdate.onEnd(update_finished);
  ESPhttpUpdate.onProgress(update_progress);
  ESPhttpUpdate.onError(update_error);
  
  Serial.print ( "Start Update:" );
  strcpy_P( UpUrl, HttpUpdateBinary );
  Serial.println ( FPSTR(HttpUpdateBinary) );
  Serial.println ( UpUrl );
  server.send(200, "text/plain", "Update started from " + String(FPSTR(HttpUpdateBinary)) + "\n" );
  
  t_httpUpdate_return ret = ESPhttpUpdate.update(client, UpUrl );
  switch (ret) {
  case HTTP_UPDATE_FAILED:
    sprintf ( ErrMsg, "HTTP_UPDATE_FAILD Error (%d): %s\n", ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str());
    Serial.printf(ErrMsg); break;
    server.send(200, "text/plain", ErrMsg);
    ESP.restart();
    break;
  case HTTP_UPDATE_NO_UPDATES:
    Serial.println ( "Update Failed" );
    server.send(200, "text/plain", "HTTP_UPDATE_NO_UPDATES\n" );
    break;
  case HTTP_UPDATE_OK:
    Serial.println ( "Update Done Restart" );
    server.send(200, "text/plain", "HTTP_UPDATE_OK\nReboot.." );
    ESP.restart();
    break;
  } // switch
}

void updateLoop()
{
  // 
}

