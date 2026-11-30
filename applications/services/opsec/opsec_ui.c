#include "opsec_ui.h"

#include <gui/elements.h>
#include <assets_icons.h>
#include <furi.h>

extern const uint8_t u8g2_font_4x6_tr[];
extern const uint8_t u8g2_font_logisoso20_tn[];

#define OPSEC_UI_GLYPH_SIZE 5

void opsec_ui_set_font(Canvas* canvas, OpsecUiFont font) {
    furi_check(canvas);
    switch(font) {
    case OpsecUiFontMicro:
        canvas_set_custom_u8g2_font(canvas, u8g2_font_4x6_tr);
        break;
    case OpsecUiFontClock:
        canvas_set_custom_u8g2_font(canvas, u8g2_font_logisoso20_tn);
        break;
    }
}
#define OPSEC_UI_HINT_GAP 3

void opsec_ui_draw_rule(Canvas* canvas, int32_t x, int32_t y, size_t width, bool dotted) {
    furi_check(canvas);
    if(!width) return;
    if(dotted) {
        for(size_t i = 0; i < width; i += 2) {
            canvas_draw_dot(canvas, x + i, y);
        }
    } else {
        canvas_draw_line(canvas, x, y, x + width - 1, y);
    }
}

void opsec_ui_draw_header(Canvas* canvas, const char* title, const char* meta) {
    furi_check(canvas);
    const size_t width = canvas_width(canvas);

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, width, OPSEC_UI_HEADER_HEIGHT);
    canvas_set_color(canvas, ColorBlack);

    if(title) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 2, 9, title);
    }
    if(meta) {
        opsec_ui_set_font(canvas, OpsecUiFontMicro);
        canvas_draw_str_aligned(canvas, width - 2, 8, AlignRight, AlignBottom, meta);
    }
    opsec_ui_draw_rule(canvas, 0, OPSEC_UI_HEADER_HEIGHT - 1, width, false);
}

void opsec_ui_draw_glyph(Canvas* canvas, int32_t x, int32_t y, OpsecUiGlyph glyph) {
    furi_check(canvas);
    switch(glyph) {
    case OpsecUiGlyphOk:
        // Hollow dot
        canvas_draw_line(canvas, x + 1, y, x + 3, y);
        canvas_draw_line(canvas, x + 1, y + 4, x + 3, y + 4);
        canvas_draw_line(canvas, x, y + 1, x, y + 3);
        canvas_draw_line(canvas, x + 4, y + 1, x + 4, y + 3);
        canvas_draw_dot(canvas, x + 2, y + 2);
        break;
    case OpsecUiGlyphUp:
        for(int32_t i = 0; i < 3; i++) {
            canvas_draw_line(canvas, x + 2 - i, y + 1 + i, x + 2 + i, y + 1 + i);
        }
        break;
    case OpsecUiGlyphDown:
        for(int32_t i = 0; i < 3; i++) {
            canvas_draw_line(canvas, x + 2 - i, y + 3 - i, x + 2 + i, y + 3 - i);
        }
        break;
    case OpsecUiGlyphLeft:
        for(int32_t i = 0; i < 3; i++) {
            canvas_draw_line(canvas, x + 1 + i, y + 2 - i, x + 1 + i, y + 2 + i);
        }
        break;
    case OpsecUiGlyphRight:
        for(int32_t i = 0; i < 3; i++) {
            canvas_draw_line(canvas, x + 3 - i, y + 2 - i, x + 3 - i, y + 2 + i);
        }
        break;
    case OpsecUiGlyphBack:
        // Return arrow
        canvas_draw_line(canvas, x + 1, y + 1, x + 3, y + 1);
        canvas_draw_line(canvas, x + 4, y + 2, x + 4, y + 3);
        canvas_draw_line(canvas, x + 1, y + 4, x + 3, y + 4);
        canvas_draw_dot(canvas, x, y + 1);
        canvas_draw_line(canvas, x + 1, y, x + 1, y + 2);
        break;
    }
}

size_t opsec_ui_hint_width(Canvas* canvas, const char* label) {
    furi_check(canvas);
    canvas_set_font(canvas, FontSecondary);
    size_t width = OPSEC_UI_GLYPH_SIZE;
    if(label && label[0]) width += OPSEC_UI_HINT_GAP - 1 + canvas_string_width(canvas, label);
    return width;
}

size_t
    opsec_ui_draw_hint(Canvas* canvas, int32_t x, int32_t y, OpsecUiGlyph glyph, const char* label) {
    furi_check(canvas);
    opsec_ui_draw_glyph(canvas, x, y - OPSEC_UI_GLYPH_SIZE - 1, glyph);
    size_t width = OPSEC_UI_GLYPH_SIZE;
    if(label && label[0]) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, x + OPSEC_UI_GLYPH_SIZE + OPSEC_UI_HINT_GAP - 1, y, label);
        width += OPSEC_UI_HINT_GAP - 1 + canvas_string_width(canvas, label);
    }
    return width;
}

#define OPSEC_UI_WARNING_MARK_W 3

size_t opsec_ui_chip_width(Canvas* canvas, const char* label) {
    furi_check(canvas);
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    return canvas_string_width(canvas, label) + 5;
}

static size_t
    opsec_ui_chip_width_styled(Canvas* canvas, const char* label, OpsecUiChipStyle style) {
    size_t width = opsec_ui_chip_width(canvas, label);
    if(style == OpsecUiChipWarning) width += OPSEC_UI_WARNING_MARK_W;
    return width;
}

size_t opsec_ui_draw_chip(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    const char* label,
    OpsecUiChipStyle style) {
    furi_check(canvas);
    furi_check(label);

    const size_t width = opsec_ui_chip_width_styled(canvas, label, style);
    int32_t text_x = x + 3;
    const size_t height = OPSEC_UI_CHIP_HEIGHT;

    switch(style) {
    case OpsecUiChipWarning:
        canvas_draw_rbox(canvas, x, y, width, height, 1);
        canvas_set_color(canvas, ColorWhite);
        // "!" marker: 1px bar and dot
        canvas_draw_line(canvas, x + 2, y + 2, x + 2, y + 4);
        canvas_draw_dot(canvas, x + 2, y + 6);
        text_x += OPSEC_UI_WARNING_MARK_W;
        break;
    case OpsecUiChipSolid:
        canvas_draw_rbox(canvas, x, y, width, height, 1);
        canvas_set_color(canvas, ColorWhite);
        break;
    case OpsecUiChipOutline:
        canvas_draw_rframe(canvas, x, y, width, height, 1);
        break;
    case OpsecUiChipMuted:
        for(size_t i = 1; i < width - 1; i += 2) {
            canvas_draw_dot(canvas, x + i, y);
            canvas_draw_dot(canvas, x + i, y + height - 1);
        }
        for(size_t i = 2; i < height - 1; i += 2) {
            canvas_draw_dot(canvas, x, y + i);
            canvas_draw_dot(canvas, x + width - 1, y + i);
        }
        break;
    }

    canvas_draw_str(canvas, text_x, y + height - 2, label);
    canvas_set_color(canvas, ColorBlack);
    return width;
}

void opsec_ui_draw_selection(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    furi_check(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rbox(canvas, x, y, width, height, 1);
    canvas_set_color(canvas, ColorWhite);
}

void opsec_ui_draw_meter(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t width,
    uint32_t value,
    uint32_t max) {
    furi_check(canvas);
    if(width < 3) return;
    // Dotted track with solid end caps, filled portion is 2px tall
    opsec_ui_draw_rule(canvas, x, y + 1, width, true);
    canvas_draw_line(canvas, x, y, x, y + 2);
    canvas_draw_line(canvas, x + width - 1, y, x + width - 1, y + 2);
    if(max) {
        if(value > max) value = max;
        size_t fill = (size_t)(((uint64_t)(width - 2) * value) / max);
        if(fill) canvas_draw_box(canvas, x + 1, y, fill, 3);
    }
}

void opsec_ui_draw_scrollbar(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t height,
    size_t pos,
    size_t total) {
    elements_scrollbar_pos(canvas, x, y, height, pos, total);
}

void opsec_ui_draw_surface(Canvas* canvas, int32_t x, int32_t y, size_t width, size_t height) {
    furi_check(canvas);
    // 1/8 density: every other row and column, alternating phase per pair.
    // Anchored to screen coordinates so adjacent surfaces tile seamlessly.
    for(int32_t py = y; py < y + (int32_t)height; py++) {
        if(py & 1) continue;
        for(int32_t px = x; px < x + (int32_t)width; px++) {
            if(px & 1) continue;
            if(((px >> 1) + (py >> 1)) & 1) continue;
            canvas_draw_dot(canvas, px, py);
        }
    }
}

void opsec_ui_draw_battery(Canvas* canvas, int32_t x, int32_t y, uint8_t percent, bool charging) {
    furi_check(canvas);
    if(percent > 100) percent = 100;
    // Body 11x7 + 1x3 terminal
    canvas_draw_rframe(canvas, x, y, 12, 7, 1);
    canvas_draw_line(canvas, x + 12, y + 2, x + 12, y + 4);
    const size_t fill = (8 * percent + 50) / 100;
    if(fill) canvas_draw_box(canvas, x + 2, y + 2, fill, 3);
    if(charging) {
        // Small bolt cut out of the body
        canvas_set_color(canvas, ColorXOR);
        canvas_draw_line(canvas, x + 7, y + 1, x + 5, y + 3);
        canvas_draw_line(canvas, x + 5, y + 3, x + 7, y + 3);
        canvas_draw_line(canvas, x + 7, y + 3, x + 5, y + 5);
        canvas_set_color(canvas, ColorBlack);
    }
}

void opsec_ui_draw_mark(Canvas* canvas, int32_t x, int32_t y) {
    furi_check(canvas);
    canvas_draw_icon(canvas, x, y, &I_OpsecMark_11x11);
}

void opsec_ui_draw_logo(Canvas* canvas, int32_t x, int32_t y) {
    furi_check(canvas);
    canvas_draw_icon(canvas, x, y, &I_OpsecLogo_29x7);
}
