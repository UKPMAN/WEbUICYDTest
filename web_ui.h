#ifndef WEB_UI_H
#define WEB_UI_H

// ═══════════════════════════════════════════════════════════════════════════
// HaleHound-CYD Web UI
// Starts a WiFi access point + web server that serves a DEDSEC-styled
// browser dashboard straight off the SD card (no page content in flash —
// edit the files on the SD card and reload the browser, no reflash needed).
// Created: 2026-12-26
// ═══════════════════════════════════════════════════════════════════════════

#include <Arduino.h>

// Launch the Web UI screen (Tools menu entry point)
void webUIScreen();

#endif // WEB_UI_H
