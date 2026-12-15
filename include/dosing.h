#ifndef dosing_h
#define dosing_h

#include <Arduino.h>
#include "mqtt.h"
#include "settings.h"

const int VALVE_PIN = 16;
const unsigned long DOSE_NO_FLOW_MS = 10000;   // so lange darf das Gewicht nicht steigen
const float DOSE_NO_FLOW_G = 1.0;
const unsigned long DOSE_NO_SAMPLE_MS = 2000;  // ohne Messwerte sofort schliessen
const unsigned long DOSE_SETTLE_MIN_MS = 1500; // Filter braucht Zeit fuer den Endwert
const unsigned long DOSE_SETTLE_MAX_MS = 6000;
const float DOSE_EMPTY_G = 20.0;               // darunter gilt die Waage als abgeraeumt
const float DOSE_REMOVED_G = 5.0;              // so viel muss vom Endgewicht weggenommen sein
const byte DOSE_STOP_SAMPLES = 2;              // gegen einzelne Ausreisser
const byte DOSE_RATE_SAMPLES = 10;             // Durchfluss ueber ca. 1 s, sonst dominiert das Rauschen
const byte DOSE_RATE_MIN_SAMPLES = 4;

enum TDosingState { DOSE_IDLE, DOSE_RUNNING, DOSE_SETTLING, DOSE_DONE, DOSE_STOPPED, DOSE_ERROR };

inline TDosingState dosingState = DOSE_IDLE;
inline float doseStart = 0.0;
inline float doseTarget = 0.0;
inline float doseResult = 0.0;
inline unsigned long doseStartedAt = 0;
inline unsigned long doseClosedAt = 0;
inline unsigned long doseLastSampleAt = 0;
inline unsigned long doseProgressAt = 0;
inline float doseProgressWeight = 0.0;
inline byte doseReached = 0;
inline float doseRate = 0.0;                          // Durchfluss in g/s
inline float doseSampleMs = 0.0;                      // gemessener Abstand der Messwerte
inline float doseHistoryWeight[DOSE_RATE_SAMPLES];
inline unsigned long doseHistoryTime[DOSE_RATE_SAMPLES];
inline byte doseHistoryCount = 0;
inline byte doseHistoryPos = 0;
inline const char* doseError = "";
inline bool valveOpen = false;

inline void setValve(bool open)
{
  valveOpen = open;
  digitalWrite(VALVE_PIN, open == ConfigDosing.valveActiveHigh ? HIGH : LOW);
}

inline bool DosingActive()
{
  return dosingState == DOSE_RUNNING || dosingState == DOSE_SETTLING;
}

inline const char* DosingStateName()
{
  switch (dosingState) {
    case DOSE_RUNNING:  return "running";
    case DOSE_SETTLING: return "settling";
    case DOSE_DONE:     return "done";
    case DOSE_STOPPED:  return "stopped";
    case DOSE_ERROR:    return "error";
    default:            return "idle";
  }
}

// Im Ruhezustand die gespeicherte Sollmenge, sonst die des laufenden Vorgangs
inline float DosingTarget()
{
  return dosingState == DOSE_IDLE ? ConfigDosing.target : doseTarget;
}

inline float DosedWeight(float net)
{
  if (dosingState == DOSE_IDLE) return 0.0;
  if (DosingActive()) return net - doseStart;
  return doseResult;
}

inline void DosingFail(const char* message, float net)
{
  setValve(false);
  doseResult = net - doseStart;
  doseError = message;
  dosingState = DOSE_ERROR;
}

// Schliesst das Ventil in jedem Fall
inline void DosingStop(float net)
{
  setValve(false);
  if (DosingActive()) {
    doseResult = net - doseStart;
    dosingState = DOSE_STOPPED;
  }
}

inline void updateDoseRate(float dosed, unsigned long now)
{
  byte oldest = doseHistoryCount < DOSE_RATE_SAMPLES ? 0 : doseHistoryPos;
  if (doseHistoryCount >= DOSE_RATE_MIN_SAMPLES && now != doseHistoryTime[oldest]) {
    float rate = (dosed - doseHistoryWeight[oldest]) * 1000.0 / (now - doseHistoryTime[oldest]);
    doseRate = rate > 0.0 ? rate : 0.0;
    doseSampleMs = float(now - doseHistoryTime[oldest]) / (doseHistoryCount < DOSE_RATE_SAMPLES ? doseHistoryCount : DOSE_RATE_SAMPLES);
  }
  doseHistoryWeight[doseHistoryPos] = dosed;
  doseHistoryTime[doseHistoryPos] = now;
  doseHistoryPos = (doseHistoryPos + 1) % DOSE_RATE_SAMPLES;
  if (doseHistoryCount < DOSE_RATE_SAMPLES) doseHistoryCount++;
}

// Liefert "" bei Erfolg, sonst den Fehlertext
inline String DosingStart(float target, float net, bool stable, unsigned long now)
{
  if (DosingActive()) return "Dosierung laeuft bereits";
  if (target <= ConfigDosing.overrun) return "Sollmenge muss groesser als der Nachlauf sein";
  if (!stable) return "Waage ist nicht ruhig";

  doseStart = net;
  doseTarget = target;
  doseResult = 0.0;
  doseError = "";
  doseReached = 0;
  doseRate = 0.0;
  doseSampleMs = 0.0;
  doseHistoryCount = 0;
  doseHistoryPos = 0;
  doseStartedAt = now;
  doseLastSampleAt = now;
  doseProgressAt = now;
  doseProgressWeight = 0.0;
  dosingState = DOSE_RUNNING;
  setValve(true);
  return "";
}

// Mit jedem Rohwert aufrufen. Der gefilterte Wert waere fuer das Abschalten zu spaet.
inline void DosingSample(float rawNet, unsigned long now)
{
  if (dosingState != DOSE_RUNNING) return;
  float dosed = rawNet - doseStart;
  doseLastSampleAt = now;

  if (dosed >= doseProgressWeight + DOSE_NO_FLOW_G) {
    doseProgressWeight = dosed;
    doseProgressAt = now;
  }

  updateDoseRate(dosed, now);

  // Bis das Ventil wirklich zu ist, laeuft es weiter: im Mittel ein halber Messabstand bis zum
  // Erkennen, ein Messabstand fuer die Bestaetigung und die Schaltzeit
  float leadMs = ConfigDosing.valveMs + doseSampleMs * (DOSE_STOP_SAMPLES - 0.5);
  float lead = doseRate * leadMs / 1000.0;
  doseReached = dosed >= doseTarget - ConfigDosing.overrun - lead ? doseReached + 1 : 0;
  if (doseReached >= DOSE_STOP_SAMPLES) {
    setValve(false);
    doseClosedAt = now;
    dosingState = DOSE_SETTLING;
  }
}

// loop() merkt sich die Zeit vor der Webanfrage: "since" kann also spaeter sein als "now".
// Ohne diese Pruefung ergibt die Differenz einen riesigen Wert.
inline unsigned long doseElapsed(unsigned long now, unsigned long since)
{
  long elapsed = (long)(now - since);
  return elapsed > 0 ? elapsed : 0;
}

// In jedem loop()-Durchlauf aufrufen, auch wenn keine Messwerte kommen
inline void DosingWatch(float net, bool stable, unsigned long now)
{
  if (dosingState == DOSE_RUNNING) {
    if (doseElapsed(now, doseLastSampleAt) > DOSE_NO_SAMPLE_MS) {
      DosingFail("Keine Messwerte", net);
    } else if (doseElapsed(now, doseStartedAt) > ConfigDosing.timeoutSeconds * 1000UL) {
      DosingFail("Zeitlimit erreicht", net);
    } else if (doseElapsed(now, doseProgressAt) > DOSE_NO_FLOW_MS) {
      DosingFail("Kein Durchfluss", net);
    }
  } else if (dosingState == DOSE_SETTLING) {
    unsigned long waited = doseElapsed(now, doseClosedAt);
    if ((stable && waited >= DOSE_SETTLE_MIN_MS) || waited >= DOSE_SETTLE_MAX_MS) {
      doseResult = net - doseStart;
      dosingState = DOSE_DONE;
    }
  } else if (dosingState != DOSE_IDLE) {
    // Behaelter abgenommen: zurueck in den Anfangszustand. Das Absinken muss mitpruefen,
    // sonst waere das Ergebnis einer kleinen Dosierung unter 20 g sofort weg.
    bool removed = doseStart + doseResult - net >= DOSE_REMOVED_G;
    if (stable && net <= DOSE_EMPTY_G && removed) {
      dosingState = DOSE_IDLE;
      doseError = "";
    }
  }
}

#endif
