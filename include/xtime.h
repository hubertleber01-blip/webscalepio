#ifndef xtime_h
#define xtime_h

#include <TimeLib.h>
#include "mqtt.h"

const unsigned long DEFAULT_TIME = 1357041600; // Jan 1 2013 - paul, perhaps we define in time.h?
static const char ntpServerName[] = "pool.ntp.org";
const int timeZone = 1;     // Central European Time
inline unsigned long lastTick=0, uptime = 0;
inline unsigned long lastNTPCheck=0;
inline unsigned long lastReadTime=0;

// CODE ----------------------------------------------------------------
inline void ntptimeloop(unsigned long mil )
{
  if (mil - lastNTPCheck >= 2000) {
    lastNTPCheck = mil;
    if (timeStatus() == timeNotSet) {
      setTime(getNtpTime());
    }  
  }  
  // Uptime calculation
  if (millis() - lastTick >= 1000) {
    lastTick = millis();
    uptime += 1;
  }
  if (millis() - lastReadTime >= (60000 * 5)) { // alle 5 Minuten
    lastReadTime = millis();
    setTime(getNtpTime());
  }

}


#endif
