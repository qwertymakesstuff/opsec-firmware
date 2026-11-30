/**
 * @file opsec_ui.h
 * @brief OPSEC UI components for the 128x64 monochrome display.
 *
 * Small, allocation-free drawing helpers that give OPSEC screens and OPSEC
 * applications a shared visual vocabulary:
 *
 *  - header:     bold title, optional monospaced meta text, 1px rule
 *  - chip:       compact status tag, outlined (idle) or solid (active)
 *  - hint:       key glyph plus label, for on-screen key legends
 *  - selection:  standard highlighted row
 *  - meter:      thin progress / level bar
 *  - glyph:      5x5 key glyphs (OK, arrows, back)
 *
 * Typography roles:
 *  - FontPrimary   titles and focused items
 *  - FontSecondary body text and labels
 *  - FontKeyboard  monospaced data: values, identifiers
 *  - OpsecUiFontMicro  chips, counters, metadata
 *  - OpsecUiFontClock  clock and large numeric readouts
 *
 * Design tokens. The panel is a 1-bit LCD with a fixed backlight, so the
 * OPSEC palette is expressed as pixel treatments, never as colours:
 *
 *  | Token              | Intent                | On the panel                       |
 *  |--------------------|-----------------------|------------------------------------|
 *  | Background         | near-black            | unlit pixels (dark mode inverts)   |
 *  | Surface            | dark charcoal         | sparse 1/8 dither, no text on it   |
 *  | Text primary       | off-white             | lit pixels, FontPrimary/Secondary  |
 *  | Text secondary     | subdued gray          | OpsecUiFontMicro, dotted rules     |
 *  | Accent             | muted tactical green  | solid inverted fill + green LED    |
 *  | Warning            | restrained amber/red  | solid chip with "!" + amber/red LED|
 *
 * All helpers draw with ColorBlack ("lit" pixels) and restore the canvas
 * color to ColorBlack before returning.
 */
#pragma once

#include <gui/canvas.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Height of the area used by opsec_ui_draw_header(), including the rule */
#define OPSEC_UI_HEADER_HEIGHT 12

/** Height of a chip */
#define OPSEC_UI_CHIP_HEIGHT 9

/** OPSEC supplementary fonts (only linked in when used) */
typedef enum {
    OpsecUiFontMicro, /**< 4x6, technical labels, chips, counters */
    OpsecUiFontClock, /**< Logisoso 20px numerals, clock and large readouts */
} OpsecUiFont;

/** Select an OPSEC supplementary font */
void opsec_ui_set_font(Canvas* canvas, OpsecUiFont font);

/** Key glyphs */
typedef enum {
    OpsecUiGlyphOk,
    OpsecUiGlyphUp,
    OpsecUiGlyphDown,
    OpsecUiGlyphLeft,
    OpsecUiGlyphRight,
    OpsecUiGlyphBack,
} OpsecUiGlyph;

/** Chip style */
typedef enum {
    OpsecUiChipOutline, /**< idle / informational */
    OpsecUiChipSolid, /**< active / attention */
    OpsecUiChipMuted, /**< dotted outline: unavailable / disabled */
    OpsecUiChipWarning, /**< solid with "!" marker: warning / error */
} OpsecUiChipStyle;

/** Draw a screen header: title on the left, optional meta on the right
 * and a full-width 1px rule underneath.
 *
 * @param      canvas  Canvas instance
 * @param      title   title text, may be NULL
 * @param      meta    right aligned monospaced text, may be NULL
 */
void opsec_ui_draw_header(Canvas* canvas, const char* title, const char* meta);

/** Draw a horizontal rule
 *
 * @param      canvas  Canvas instance
 * @param      x       left
 * @param      y       row
 * @param      width   width in pixels
 * @param      dotted  draw every other pixel
 */
void opsec_ui_draw_rule(Canvas* canvas, int32_t x, int32_t y, size_t width, bool dotted);

/** Draw a 5x5 key glyph with its top-left corner at x,y */
void opsec_ui_draw_glyph(Canvas* canvas, int32_t x, int32_t y, OpsecUiGlyph glyph);

/** Draw a key hint: glyph + label. Baseline of the label is y.
 *
 * @return     total width in pixels
 */
size_t
    opsec_ui_draw_hint(Canvas* canvas, int32_t x, int32_t y, OpsecUiGlyph glyph, const char* label);

/** Width a hint would take */
size_t opsec_ui_hint_width(Canvas* canvas, const char* label);

/** Draw a chip with top-left corner at x,y. Uses OpsecUiFontMicro.
 *
 * @return     chip width in pixels
 */
size_t opsec_ui_draw_chip(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    const char* label,
    OpsecUiChipStyle style);

/** Width a chip would take */
size_t opsec_ui_chip_width(Canvas* canvas, const char* label);

/** Draw the standard selection highlight. After this call the canvas color
 * is ColorWhite so that content drawn next appears inverted inside the
 * selection; call canvas_set_color(canvas, ColorBlack) when done.
 */
void opsec_ui_draw_selection(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height);

/** Draw a thin meter (progress, signal, level)
 *
 * @param      value  0..max
 */
void opsec_ui_draw_meter(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    uint32_t value,
    uint32_t max);

/** Draw a slim vertical scrollbar occupying the 3 columns left of x
 * (same footprint as elements_scrollbar_pos)
 */
void opsec_ui_draw_scrollbar(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t height,
    size_t pos,
    size_t total);

/** Fill an area with the Surface tone (sparse dither). Use behind icons and
 * empty structure only; never place text directly on a surface.
 */
void opsec_ui_draw_surface(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height);

/** Width of the battery glyph */
#define OPSEC_UI_BATTERY_WIDTH 13

/** Draw a 13x7 battery glyph
 *
 * @param      percent   0..100
 * @param      charging  draws a charge marker in place of the fill gap
 */
void opsec_ui_draw_battery(Canvas* canvas, int32_t x, int32_t y, uint8_t percent, bool charging);

/** Draw the OPSEC mark (11x11) */
void opsec_ui_draw_mark(Canvas* canvas, int32_t x, int32_t y);

/** Draw the small OPSEC logotype (29x7) */
void opsec_ui_draw_logo(Canvas* canvas, int32_t x, int32_t y);

#ifdef __cplusplus
}
#endif
