#ifndef waage_h
#define waage_h

#include <Arduino.h>

const int MODE_FABRIC = 3;

// Von main.cpp bereitgestellt, in mqtt.cpp genutzt
const char* UnitName();
const char* ModeName();
float FabricWeight(float net);
float FabricMeters(float net);
long PieceCount(float net);

// Von fwupdate.cpp bereitgestellt
void updateLoop();

#endif
