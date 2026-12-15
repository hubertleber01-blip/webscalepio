#ifndef heap_h
#define heap_h

#include <Arduino.h>
#include <umm_malloc/umm_heap_select.h>

// HeapSelectIram am Anfang eines Blocks: Strings und JSON darin belegen den zweiten Heap im IRAM.
// Den gibt es nur in der Umgebung esp12e-speicher, sonst ist die Anweisung wirkungslos.

inline uint32_t minFreeHeap = UINT32_MAX;

inline void trackHeap()
{
  HeapSelectDram dram;
  uint32_t freeHeap = ESP.getFreeHeap();
  if (freeHeap < minFreeHeap) minFreeHeap = freeHeap;
}

#endif
