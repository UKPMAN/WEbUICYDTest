// ═══════════════════════════════════════════════════════════════════════════
// HaleHound-CYD Web UI
// Starts a WiFi access point and a web server that serves a browser
// dashboard straight off the SD card, under /web/ (index.html, style.css,
// app.js). Nothing about the page content lives in flash — edit the files
// on the SD card and refresh the browser, no reflash needed.
// Created: 2026-12-26
// ═══════════════════════════════════════════════════════════════════════════

#include "web_ui.h"
#include "cyd_config.h"
#include "shared.h"
#include "utils.h"
#include "touch_buttons.h"
#include "icon.h"
#include "spi_manager.h"
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <WebServer.h>
#include <TFT_eSPI.h>

extern TFT_eSPI tft;

// Defined in HaleHound-CYD.ino, no header for these
extern void drawStatusBar();
extern void drawInoIconBar();

// ═══════════════════════════════════════════════════════════════════════════
// CONFIG — change these if you want a different network name/password
// ═══════════════════════════════════════════════════════════════════════════

#define WEBUI_AP_SSID  "DEDSEC-CYD"
#define WEBUI_AP_PASS  "dedsec1337"   // 8+ chars required for WPA2; "" = open network
#define WEBUI_SD_ROOT  "/web"          // files live under this folder on the SD card

// ═══════════════════════════════════════════════════════════════════════════
// SCREEN LAYOUT
// ═══════════════════════════════════════════════════════════════════════════

#define WU_TITLE_Y    SCALE_Y(55)
#define WU_LINE1_Y    SCALE_Y(95)
#define WU_LINE2_Y    SCALE_Y(115)
#define WU_LINE3_Y    SCALE_Y(135)
#define WU_LINE4_Y    SCALE_Y(155)
#define WU_PULSE_Y    SCALE_Y(185)
#define WU_HINT_Y     SCALE_Y(210)
#define WU_STOP_BTN_X SCALE_X(SCREEN_WIDTH / 2 - 60)
#define WU_STOP_BTN_Y SCALE_Y(240)
#define WU_STOP_BTN_W SCALE_W(120)
#define WU_STOP_BTN_H SCALE_H(32)

// Heap-allocated on demand rather than a permanent static object: a
// WebServer costs a few hundred bytes of RAM that this board's DRAM budget
// can't spare sitting idle every time the Web UI isn't actually running.
static WebServer *webUiServer = nullptr;
static volatile uint32_t webUiHitCount = 0;

// ═══════════════════════════════════════════════════════════════════════════
// SD CARD MOUNT (mirrors the pattern used elsewhere in this codebase)
// ═══════════════════════════════════════════════════════════════════════════

static bool webUiMountSD() {
    spiDeselect();
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);

    if (!SD.begin(SD_CS)) {
        SPI.begin(18, 19, 23, SD_CS);
        if (!SD.begin(SD_CS, SPI, 4000000)) {
            return false;
        }
    }
    return SD.exists(WEBUI_SD_ROOT "/index.html");
}

// ═══════════════════════════════════════════════════════════════════════════
// WEB SERVER HANDLERS
// ═══════════════════════════════════════════════════════════════════════════

static String webUiContentType(const String &path) {
    if (path.endsWith(".html")) return "text/html";
    if (path.endsWith(".css"))  return "text/css";
    if (path.endsWith(".js"))   return "application/javascript";
    if (path.endsWith(".json")) return "application/json";
    if (path.endsWith(".svg"))  return "image/svg+xml";
    if (path.endsWith(".png"))  return "image/png";
    if (path.endsWith(".ico"))  return "image/x-icon";
    return "text/plain";
}

// Serves any file requested under WEBUI_SD_ROOT on the SD card.
// "/" maps to "/web/index.html". Nothing here is baked into flash.
static void webUiHandleFile() {
    webUiHitCount++;

    String uri = webUiServer->uri();
    if (uri == "/") uri = "/index.html";

    String path = String(WEBUI_SD_ROOT) + uri;

    if (!SD.exists(path)) {
        webUiServer->send(404, "text/plain",
            "404 — not found on SD card: " + path +
            "\nMake sure your web UI files are under " WEBUI_SD_ROOT "/ on the SD card root.");
        return;
    }

    File f = SD.open(path, FILE_READ);
    if (!f) {
        webUiServer->send(500, "text/plain", "500 — could not open file on SD card");
        return;
    }

    webUiServer->streamFile(f, webUiContentType(path));
    f.close();
}

// Rejects anything that isn't a plain absolute path, and specifically blocks
// ".." so a request can't walk outside the SD card's intended folders.
static bool webUiPathSafe(const String &path) {
    if (!path.startsWith("/")) return false;
    if (path.indexOf("..") != -1) return false;
    if (path.length() > 180) return false;
    return true;
}

// Real control #1: browse the actual capture/loot folders this firmware
// already writes to (/capture, /eapol, /rfid, /wardriving, /wp_loot, ...)
// and pull files off over WiFi instead of pulling the SD card.
static void webUiHandleListFiles() {
    webUiHitCount++;

    String dir = "/";
    if (webUiServer->hasArg("dir")) dir = webUiServer->arg("dir");

    if (!webUiPathSafe(dir)) {
        webUiServer->send(400, "application/json", "{\"error\":\"bad path\"}");
        return;
    }

    File root = SD.open(dir);
    if (!root || !root.isDirectory()) {
        webUiServer->send(404, "application/json", "{\"error\":\"not a directory\"}");
        if (root) root.close();
        return;
    }

    String out = "{\"dir\":\"" + dir + "\",\"entries\":[";
    bool first = true;
    File entry = root.openNextFile();
    while (entry) {
        String name = String(entry.name());
        int slash = name.lastIndexOf('/');
        if (slash != -1) name = name.substring(slash + 1);

        if (!first) out += ",";
        first = false;
        out += "{\"name\":\"" + name + "\",\"dir\":" + (entry.isDirectory() ? "true" : "false") +
               ",\"size\":" + String((unsigned long)entry.size()) + "}";

        entry.close();
        entry = root.openNextFile();
    }
    out += "]}";
    root.close();

    webUiServer->send(200, "application/json", out);
}

// Real control #2: download a specific file straight to the phone/laptop
// browsing the dashboard, instead of needing to pull the SD card.
static void webUiHandleDownload() {
    webUiHitCount++;

    if (!webUiServer->hasArg("path")) {
        webUiServer->send(400, "text/plain", "missing ?path=");
        return;
    }

    String path = webUiServer->arg("path");
    if (!webUiPathSafe(path) || path == "/") {
        webUiServer->send(400, "text/plain", "bad path");
        return;
    }
    if (!SD.exists(path)) {
        webUiServer->send(404, "text/plain", "not found: " + path);
        return;
    }

    File f = SD.open(path, FILE_READ);
    if (!f || f.isDirectory()) {
        webUiServer->send(400, "text/plain", "not a file");
        if (f) f.close();
        return;
    }

    String name = path;
    int slash = name.lastIndexOf('/');
    if (slash != -1) name = name.substring(slash + 1);

    webUiServer->sendHeader("Content-Disposition", "attachment; filename=\"" + name + "\"");
    webUiServer->streamFile(f, "application/octet-stream");
    f.close();
}

// Real control #3: reboot the device from the browser. The response is sent
// before the actual restart happens (see the main loop below) so the
// browser gets its acknowledgement before the WiFi connection drops.
static volatile bool webUiRebootRequested = false;

static void webUiHandleReboot() {
    webUiHitCount++;
    webUiServer->send(200, "text/plain", "Rebooting...");
    webUiRebootRequested = true;
}

// Live status JSON polled by the dashboard's JS for the "live" stat cards.
// Built by hand with snprintf rather than ArduinoJson: that dependency was
// declared but never actually used anywhere else in this project, so pulling
// it in for real here was adding its library code + static data to a binary
// that's already right at the ESP32's DRAM limit on the HAT build.
static void webUiHandleStatus() {
    webUiHitCount++;

    char json[192];
    snprintf(json, sizeof(json),
        "{\"fw\":\"%s\",\"uptime_ms\":%lu,\"free_heap\":%u,\"ap_clients\":%d,\"hits\":%lu}",
        FW_FULL_VERSION,
        (unsigned long)millis(),
        (unsigned)ESP.getFreeHeap(),
        (int)WiFi.softAPgetStationNum(),
        (unsigned long)webUiHitCount);

    webUiServer->send(200, "application/json", json);
}

// ═══════════════════════════════════════════════════════════════════════════
// ON-DEVICE SCREEN (what you see on the CYD while the Web UI is running)
// ═══════════════════════════════════════════════════════════════════════════

static void webUiDrawRunningScreen(const IPAddress &ip) {
    tft.fillScreen(TFT_BLACK);
    drawStatusBar();
    drawInoIconBar();
    drawGlitchTitle(WU_TITLE_Y, "WEB UI");

    tft.setTextColor(HALEHOUND_CYAN, TFT_BLACK);
    tft.setCursor(SCALE_X(20), WU_LINE1_Y);
    tft.print("Network: " WEBUI_AP_SSID);

    tft.setCursor(SCALE_X(20), WU_LINE2_Y);
    tft.print("Password: " WEBUI_AP_PASS);

    tft.setCursor(SCALE_X(20), WU_LINE3_Y);
    tft.print("Open in browser:");

    tft.setTextColor(HALEHOUND_MAGENTA, TFT_BLACK);
    tft.setCursor(SCALE_X(20), WU_LINE4_Y);
    tft.print("http://");
    tft.print(ip);
    tft.print("/");

    drawCenteredText(WU_HINT_Y, "Connect a phone/laptop to that WiFi,", HALEHOUND_GUNMETAL, 1);
    drawCenteredText(WU_HINT_Y + SCALE_H(12), "then open the address above.", HALEHOUND_GUNMETAL, 1);

    tft.fillRoundRect(WU_STOP_BTN_X, WU_STOP_BTN_Y, WU_STOP_BTN_W, WU_STOP_BTN_H, 6, HALEHOUND_HOTPINK);
    tft.setTextColor(TFT_BLACK, HALEHOUND_HOTPINK);
    tft.setCursor(WU_STOP_BTN_X + SCALE_W(16), WU_STOP_BTN_Y + SCALE_H(10));
    tft.print("STOP SERVER");
}

// Small "is it alive" pulse + hit counter, redrawn periodically without
// touching the rest of the screen (avoids flicker / full redraws)
static void webUiDrawPulse(bool on) {
    uint16_t dotColor = on ? HALEHOUND_GREEN : HALEHOUND_GUNMETAL;
    tft.fillCircle(SCALE_X(20), WU_PULSE_Y, 5, dotColor);

    char buf[32];
    snprintf(buf, sizeof(buf), "Requests served: %lu", (unsigned long)webUiHitCount);
    tft.fillRect(SCALE_X(32), WU_PULSE_Y - 8, SCALE_W(160), 16, TFT_BLACK);
    tft.setTextColor(HALEHOUND_CYAN, TFT_BLACK);
    tft.setCursor(SCALE_X(32), WU_PULSE_Y - 4);
    tft.print(buf);
}

static void webUiDrawMessage(const char *line1, const char *line2) {
    tft.fillScreen(TFT_BLACK);
    drawStatusBar();
    drawInoIconBar();
    drawGlitchTitle(WU_TITLE_Y, "WEB UI");
    drawCenteredText(SCALE_Y(120), line1, HALEHOUND_HOTPINK, 1);
    if (line2) drawCenteredText(SCALE_Y(140), line2, HALEHOUND_GUNMETAL, 1);
    drawCenteredText(SCALE_Y(200), "Tap anywhere to go back", HALEHOUND_GUNMETAL, 1);
}

// ═══════════════════════════════════════════════════════════════════════════
// ENTRY POINT (Tools menu)
// ═══════════════════════════════════════════════════════════════════════════

void webUIScreen() {
    webUiHitCount = 0;

    tft.fillScreen(TFT_BLACK);
    drawStatusBar();
    drawInoIconBar();
    drawGlitchTitle(WU_TITLE_Y, "WEB UI");
    drawCenteredText(SCALE_Y(120), "Starting access point...", HALEHOUND_CYAN, 1);

    WiFi.mode(WIFI_AP);
    bool apOk = WiFi.softAP(WEBUI_AP_SSID, WEBUI_AP_PASS);

    if (!apOk) {
        webUiDrawMessage("Could not start access point.",
                          "Stop any other WiFi module and retry.");
        while (true) {
            touchButtonsUpdate();
            if (isTouched() || buttonPressed(BTN_BACK) || buttonPressed(BTN_BOOT)) break;
            delay(20);
        }
        waitForTouchRelease();
        WiFi.mode(WIFI_OFF);
        return;
    }

    if (!webUiMountSD()) {
        webUiDrawMessage("SD card / " WEBUI_SD_ROOT " folder not found.",
                          "Copy the web UI files to " WEBUI_SD_ROOT "/ on the SD card.");
        while (true) {
            touchButtonsUpdate();
            if (isTouched() || buttonPressed(BTN_BACK) || buttonPressed(BTN_BOOT)) break;
            delay(20);
        }
        waitForTouchRelease();
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_OFF);
        return;
    }

    webUiRebootRequested = false;

    webUiServer = new WebServer(80);
    webUiServer->on("/api/status", HTTP_GET, webUiHandleStatus);
    webUiServer->on("/api/files", HTTP_GET, webUiHandleListFiles);
    webUiServer->on("/download", HTTP_GET, webUiHandleDownload);
    webUiServer->on("/api/reboot", HTTP_POST, webUiHandleReboot);
    webUiServer->onNotFound(webUiHandleFile);
    webUiServer->begin();

    IPAddress ip = WiFi.softAPIP();
    webUiDrawRunningScreen(ip);

    bool exitRequested = false;
    unsigned long lastPulse = 0;
    bool pulseOn = false;

    while (!exitRequested) {
        webUiServer->handleClient();
        touchButtonsUpdate();

        if (webUiRebootRequested) {
            delay(300);   // give the HTTP response time to actually reach the browser
            ESP.restart();
        }

        if (isBackButtonTapped() || buttonPressed(BTN_BACK) || buttonPressed(BTN_BOOT)) {
            exitRequested = true;
            break;
        }

        if (isTouchInArea(WU_STOP_BTN_X, WU_STOP_BTN_Y, WU_STOP_BTN_W, WU_STOP_BTN_H)) {
            waitForTouchRelease();
            exitRequested = true;
            break;
        }

        unsigned long now = millis();
        if (now - lastPulse > 600) {
            pulseOn = !pulseOn;
            webUiDrawPulse(pulseOn);
            lastPulse = now;
        }

        delay(2);
    }

    // Stop serving — the AP coming down makes the server unreachable even
    // without an explicit server-side close.
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    delete webUiServer;   // free the RAM back up now that the feature is closed
    webUiServer = nullptr;
    SD.end();
    SPI.end();  // restore SPI bus to a clean state for spiManager, same as radio_test.cpp
}
