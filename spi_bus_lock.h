#ifndef SPI_BUS_LOCK_H
#define SPI_BUS_LOCK_H

// ═══════════════════════════════════════════════════════════════════════════
// Shared SPI bus mutex
//
// The NRF24 attack modules (Scanner, Analyzer, WLANJammer, ProtoKill,
// NrfSniffer, MouseJack) each run their own FreeRTOS task pinned to Core 0,
// and that task calls SPI.end()/SPI.begin() to take over the physical VSPI
// bus (pins 18/19/23) for as long as it runs.
//
// The Web UI (web_ui.cpp) serves its dashboard files from the SD card over
// that exact same physical bus, from Core 1 (the normal Arduino loop).
//
// Without coordination, those two cores can drive the same SPI lines at the
// same moment and corrupt whichever transfer is in flight. This mutex is
// the coordination: whichever side gets it first keeps the bus until it's
// done; the other side waits (briefly, with a timeout) or backs off
// cleanly instead of racing.
//
// Created: 2026-12-30
// ═══════════════════════════════════════════════════════════════════════════

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

// Function-local static: this toolchain (GCC, C++11) guarantees thread-safe
// one-time initialization of function-local statics ("magic statics"), so
// whichever core calls this first creates the mutex exactly once, safely,
// with no separate init step needed anywhere else in the firmware.
inline SemaphoreHandle_t spiBusMutex() {
    static SemaphoreHandle_t m = xSemaphoreCreateMutex();
    return m;
}

#endif // SPI_BUS_LOCK_H
