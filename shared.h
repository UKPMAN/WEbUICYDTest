#ifndef SHARED_H
#define SHARED_H

// ═══════════════════════════════════════════════════════════════════════════
// HaleHound-CYD Shared Definitions
// Color palette and shared state variables
// Created: 2026-02-06
// ═══════════════════════════════════════════════════════════════════════════

#include "cyd_config.h"

// ═══════════════════════════════════════════════════════════════════════════
// HALEHOUND COLOR PALETTE
// "DEDSEC" custom theme: black/white terminal look with a single red accent
// (Watch Dogs 2-flavoured hacker-collective palette). Variable names are
// kept as HALEHOUND_* so the ~200 existing draw calls across the codebase
// don't need to change — only the hex values moved. Use the DEDSEC_* names
// below in new code for clarity.
// Theme colors are extern — runtime-adjustable for colorblind modes
// ═══════════════════════════════════════════════════════════════════════════

// Theme colors — changed by applyColorMode() at runtime
extern uint16_t HALEHOUND_MAGENTA;   // Primary (selected items)
extern uint16_t HALEHOUND_HOTPINK;   // Accents
extern uint16_t HALEHOUND_BRIGHT;    // Highlights
extern uint16_t HALEHOUND_VIOLET;    // Accent color
extern uint16_t HALEHOUND_CYAN;      // Text color
extern uint16_t HALEHOUND_GREEN;     // Secondary accent

// Readable DEDSEC-era aliases for new code (point at the same storage above)
#define DEDSEC_RED       HALEHOUND_MAGENTA  // Primary red — selection/active state
#define DEDSEC_RED_ALERT HALEHOUND_HOTPINK  // Brighter red — alerts/active attack
#define DEDSEC_WHITE     HALEHOUND_BRIGHT   // Pure white — highlights
#define DEDSEC_RED_DIM   HALEHOUND_VIOLET   // Muted red — borders/secondary accent
#define DEDSEC_OFFWHITE  HALEHOUND_CYAN     // Soft grey-white — body text
#define DEDSEC_GREEN     HALEHOUND_GREEN    // Status green — kept for good/open reads

// Fixed colors — never change with color mode
const uint16_t HALEHOUND_DARK = 0x0861;       // #0D0D0D - Near-black charcoal panels
const uint16_t HALEHOUND_BLACK = 0x0000;      // #000000 - Pure black
const uint16_t HALEHOUND_GUNMETAL = 0x18E3;   // #1C1C1C - Gunmetal gray
const uint16_t HALEHOUND_WATERMARK_TINT = 0x2945; // #2A2A2A - Dim grey skull watermark tint
#define DEDSEC_CHARCOAL  HALEHOUND_DARK
#define DEDSEC_WATERMARK_TINT HALEHOUND_WATERMARK_TINT

// ═══════════════════════════════════════════════════════════════════════════
// LEGACY COLOR MAPPINGS (for compatibility with original code)
// Macros so they follow theme color changes at runtime
// ═══════════════════════════════════════════════════════════════════════════

#define SHREDDY_TEAL    HALEHOUND_MAGENTA
#define SHREDDY_PINK    HALEHOUND_MAGENTA
#define SHREDDY_BLACK   HALEHOUND_BLACK
#define SHREDDY_BLUE    HALEHOUND_MAGENTA
#define SHREDDY_PURPLE  HALEHOUND_VIOLET
#define SHREDDY_GREEN   HALEHOUND_GREEN
#define SHREDDY_GUNMETAL HALEHOUND_GUNMETAL

// Standard colors
#define ORANGE          HALEHOUND_MAGENTA
const uint16_t GRAY = 0x8410;
#define BLUE            HALEHOUND_MAGENTA
const uint16_t RED = 0xF800;
#define GREEN           HALEHOUND_GREEN
const uint16_t BLACK = 0x0000;
const uint16_t WHITE = 0xFFFF;
const uint16_t LIGHT_GRAY = 0xC618;
const uint16_t DARK_GRAY = HALEHOUND_GUNMETAL;

// TFT color defines
#define TFT_DARKBLUE  0x3166
#define TFT_LIGHTBLUE HALEHOUND_MAGENTA
#define TFTWHITE     0xFFFF
#define TFT_GRAY      0x8410
#define SELECTED_ICON_COLOR HALEHOUND_MAGENTA

// ═══════════════════════════════════════════════════════════════════════════
// MENU STATE VARIABLES
// ═══════════════════════════════════════════════════════════════════════════

extern bool in_sub_menu;
extern bool feature_active;
extern bool submenu_initialized;
extern bool is_main_menu;
extern bool feature_exit_requested;

// ═══════════════════════════════════════════════════════════════════════════
// CYD-SPECIFIC STATE
// ═══════════════════════════════════════════════════════════════════════════

extern bool gps_enabled;
extern bool gps_has_fix;

// VALHALLA PROTOCOL STATE
extern bool disclaimer_accepted;    // Legal disclaimer accepted (persisted in EEPROM)
extern bool blue_team_mode;         // VALHALLA blue team mode active (persisted in EEPROM)

// CC1101 PA MODULE STATE
extern bool cc1101_pa_module;       // E07-433M20S PA module active (persisted in EEPROM)

// ═══════════════════════════════════════════════════════════════════════════
// FUNCTION DECLARATIONS
// ═══════════════════════════════════════════════════════════════════════════

void displaySubmenu();

// ═══════════════════════════════════════════════════════════════════════════
// SCREEN DIMENSIONS (from cyd_config.h)
// ═══════════════════════════════════════════════════════════════════════════

#define SCREEN_WIDTH  CYD_SCREEN_WIDTH
#define SCREEN_HEIGHT CYD_SCREEN_HEIGHT

// ═══════════════════════════════════════════════════════════════════════════
// STATUS BAR HEIGHT (for GPS indicator, battery, etc.)
// ═══════════════════════════════════════════════════════════════════════════

#define STATUS_BAR_HEIGHT 0

#endif // SHARED_H
