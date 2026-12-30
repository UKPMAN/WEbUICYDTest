#ifndef NOSIFER_FONT_H
#define NOSIFER_FONT_H

// ═══════════════════════════════════════════════════════════════════════════
// Title font — bold grotesk, DEDSEC re-theme
// Swapped out the original dripping-blood "Nosifer" horror display font for
// a clean bold sans: reads like a hacker-collective terminal mark instead of
// a horror-movie poster. Symbol names are kept identical to the originals
// (Nosifer_Regular10pt7b / 12pt7b / 18pt7b) so every drawGlitchText() call
// site across the whole project (~40+ screens) keeps compiling unmodified —
// only the typeface they point at changed.
// Fonts are GNU FreeFont derivatives bundled with TFT_eSPI/Adafruit-GFX
// (OFL licensed) — no new assets to ship.
// ═══════════════════════════════════════════════════════════════════════════

// These fonts already ship inside TFT_eSPI's own Fonts/GFXFF/gfxfont.h,
// which TFT_eSPI.h pulls in automatically — including them again here
// (as earlier versions of this file did) causes "redefinition" errors.
// TFT_eSPI.h must simply be included somewhere earlier in each translation
// unit before these aliases are actually used, which it already is
// everywhere in this project (directly, or via utils.h).
#include <TFT_eSPI.h>

#define Nosifer_Regular10pt7b FreeSansBold9pt7b   // module/screen titles (~40 call sites)
#define Nosifer_Regular12pt7b FreeSansBold12pt7b  // subtitles / mode titles
#define Nosifer_Regular18pt7b FreeSansBold18pt7b  // big boot splash title

#endif // NOSIFER_FONT_H
