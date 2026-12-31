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

// Defined once in spi_bus_lock.cpp as a plain global, constructed before
// setup()/loop() ever runs. Deliberately NOT a function-local static here:
// those need a compiler-generated thread-safety "guard" variable on top of
// the handle itself (to protect against two threads racing to construct it
// on first call), which costs extra bytes of .bss for no real benefit —
// a global constructor runs once, single-threaded, before any task
// (including both NRF24 Core 0 tasks and the Web UI) starts.
extern SemaphoreHandle_t g_spiBusMutex;

inline SemaphoreHandle_t spiBusMutex() {
    return g_spiBusMutex;
}

#endif // SPI_BUS_LOCK_H
