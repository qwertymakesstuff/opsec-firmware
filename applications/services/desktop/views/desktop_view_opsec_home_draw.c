#include "desktop_view_opsec_home_draw.h"

#include <opsec/opsec_ui.h>
#include <assets_icons.h>
#include <stdio.h>

/* Shared */
#define HOME_RULE_Y 11

/* Dock layout */
#define DOCK_CELL      14
#define DOCK_GAP       2
#define DOCK_X         (128 - 3 * DOCK_CELL - 2 * DOCK_GAP - 1)
#define DOCK_Y         15
#define DOCK_CLOCK_X   3
#define DOCK_CLOCK_Y   36
#define DOCK_DATE_Y    46
#define DOCK_CHIPS_Y   53
#define DOCK_LEFT_EDGE (DOCK_X - 3)

/* Focus layout */
#define FOCUS_CLOCK_Y 38
#define FOCUS_DATE_Y  47
#define FOCUS_CHIPS_Y 54

static const char* const opsec_home_weekdays[] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
static const char* const opsec_home_months[] =
    {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

/* --- Pieces ------------------------------------------------------------- */

/* Returns the clock width. Colon is two 2x2 squares and blinks each second. */
static int32_t
    opsec_home_draw_clock(Canvas* canvas, const OpsecHomeModel* model, int32_t x, int32_t y) {
    uint8_t hour = model->hour;
    if(model->format_12h) {
        hour = hour % 12;
        if(hour == 0) hour = 12;
    }

    char hh[4];
    char mm[4];
    snprintf(hh, sizeof(hh), "%02u", hour % 100);
    snprintf(mm, sizeof(mm), "%02u", model->minute % 100);

    opsec_ui_set_font(canvas, OpsecUiFontClock);
    const int32_t hh_w = canvas_string_width(canvas, hh);
    const int32_t mm_w = canvas_string_width(canvas, mm);
    const int32_t colon_w = 7;

    canvas_draw_str(canvas, x, y, hh);
    canvas_draw_str(canvas, x + hh_w + colon_w, y, mm);
    if(model->colon_visible) {
        canvas_draw_box(canvas, x + hh_w + 2, y - 15, 2, 2);
        canvas_draw_box(canvas, x + hh_w + 2, y - 6, 2, 2);
    }

    int32_t width = hh_w + colon_w + mm_w;
    if(model->format_12h) {
        opsec_ui_set_font(canvas, OpsecUiFontMicro);
        canvas_draw_str(canvas, x + width + 2, y, model->hour < 12 ? "AM" : "PM");
        width += 2 + canvas_string_width(canvas, "AM");
    }
    return width;
}

static void
    opsec_home_format_date(const OpsecHomeModel* model, char* out, size_t size, bool year) {
    const char* weekday = (model->weekday >= 1 && model->weekday <= 7) ?
                              opsec_home_weekdays[model->weekday - 1] :
                              "---";
    const char* month =
        (model->month >= 1 && model->month <= 12) ? opsec_home_months[model->month - 1] : "---";
    if(year) {
        snprintf(out, size, "%s %02u %s %04u", weekday, model->day % 100, month, model->year);
    } else {
        snprintf(out, size, "%s %02u %s", weekday, model->day % 100, month);
    }
}

/* Battery glyph + percentage, returns width */
static int32_t opsec_home_draw_battery(
    Canvas* canvas,
    const OpsecHomeModel* model,
    int32_t x,
    int32_t baseline) {
    if(!model->battery_known) return 0;
    opsec_ui_draw_battery(canvas, x, baseline - 6, model->battery, model->charging);
    char pct[6];
    snprintf(pct, sizeof(pct), "%u%%", model->battery % 101);
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    canvas_draw_str(canvas, x + OPSEC_UI_BATTERY_WIDTH + 3, baseline, pct);
    return OPSEC_UI_BATTERY_WIDTH + 3 + canvas_string_width(canvas, pct);
}

/* Status chips left to right until right_limit. A low battery is shown as
 * a warning chip, the most important state comes first. */
static void opsec_home_draw_chips(
    Canvas* canvas,
    const OpsecHomeModel* model,
    int32_t x,
    int32_t y,
    int32_t right_limit) {
    struct {
        const char* label;
        OpsecUiChipStyle style;
    } chips[5];
    size_t count = 0;

    if(model->battery_known && model->battery <= 10 && !model->charging) {
        chips[count++] = (typeof(chips[0])){"LOW", OpsecUiChipWarning};
    }
    switch(model->sd) {
    case OpsecHomeSdOk:
        chips[count++] = (typeof(chips[0])){"SD", OpsecUiChipOutline};
        break;
    case OpsecHomeSdMissing:
        chips[count++] = (typeof(chips[0])){"NO SD", OpsecUiChipMuted};
        break;
    case OpsecHomeSdError:
        chips[count++] = (typeof(chips[0])){"SD", OpsecUiChipWarning};
        break;
    }
    // An active radio is worth attention on a security device
    chips[count++] =
        (typeof(chips[0])){"BT", model->bt_active ? OpsecUiChipSolid : OpsecUiChipMuted};
    chips[count++] =
        (typeof(chips[0])){"PIN", model->pin_set ? OpsecUiChipOutline : OpsecUiChipMuted};
    if(model->stealth) chips[count++] = (typeof(chips[0])){"MUTE", OpsecUiChipOutline};

    for(size_t i = 0; i < count; i++) {
        size_t width = opsec_ui_chip_width(canvas, chips[i].label);
        if(chips[i].style == OpsecUiChipWarning) width += 3; // "!" marker
        if(x + (int32_t)width > right_limit) break;
        x += opsec_ui_draw_chip(canvas, x, y, chips[i].label, chips[i].style) + 2;
    }
}

/* --- Dock glyphs -------------------------------------------------------- */

static void opsec_home_glyph_lock(Canvas* canvas, int32_t x, int32_t y) {
    // 9x11 padlock centered in a 14px cell
    x += 2;
    y += 1;
    canvas_draw_line(canvas, x + 3, y, x + 5, y);
    canvas_draw_line(canvas, x + 2, y + 1, x + 2, y + 4);
    canvas_draw_line(canvas, x + 6, y + 1, x + 6, y + 4);
    canvas_draw_rframe(canvas, x, y + 5, 9, 7, 1);
    canvas_draw_line(canvas, x + 4, y + 7, x + 4, y + 9);
}

static void opsec_home_glyph_profile(Canvas* canvas, int32_t x, int32_t y) {
    // ID card: frame, head, shoulders, two text lines
    canvas_draw_rframe(canvas, x, y + 2, 14, 10, 1);
    canvas_draw_frame(canvas, x + 3, y + 4, 3, 3);
    canvas_draw_line(canvas, x + 2, y + 9, x + 6, y + 9);
    canvas_draw_line(canvas, x + 8, y + 5, x + 11, y + 5);
    canvas_draw_line(canvas, x + 8, y + 8, x + 11, y + 8);
}

static void opsec_home_draw_icon_centered(Canvas* canvas, int32_t x, int32_t y, const Icon* icon) {
    const int32_t w = icon_get_width(icon);
    const int32_t h = icon_get_height(icon);
    canvas_draw_icon(canvas, x + (DOCK_CELL - w) / 2, y + (DOCK_CELL - h) / 2, icon);
}

static void opsec_home_clear_cell(Canvas* canvas, int32_t x, int32_t y) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x - 1, y - 1, DOCK_CELL + 2, DOCK_CELL + 2);
    canvas_set_color(canvas, ColorBlack);
}

/* D-pad cross: each cell shows what the physical button does */
static void opsec_home_draw_dock(Canvas* canvas, const OpsecHomeModel* model) {
    const int32_t step = DOCK_CELL + DOCK_GAP;
    const int32_t cx = DOCK_X + step;
    const int32_t cy = DOCK_Y + step;

    // Charcoal surface behind the pad, cells are cleared pads on top
    opsec_ui_draw_surface(canvas, DOCK_X - 1, DOCK_Y - 1, 3 * step + 1, 3 * step + 1);

    // Up: lock
    opsec_home_clear_cell(canvas, cx, DOCK_Y);
    opsec_home_glyph_lock(canvas, cx, DOCK_Y);

    // Down: files
    opsec_home_clear_cell(canvas, cx, DOCK_Y + 2 * step);
    opsec_home_draw_icon_centered(canvas, cx, DOCK_Y + 2 * step, &A_FileManager_14);

    // Left: favourite (default: Apps)
    opsec_home_clear_cell(canvas, DOCK_X, cy);
    opsec_home_draw_icon_centered(
        canvas, DOCK_X, cy, model->dock_left ? model->dock_left : &A_Plugins_14);

    // Right: favourite (default: Profile)
    opsec_home_clear_cell(canvas, DOCK_X + 2 * step, cy);
    if(model->dock_right) {
        opsec_home_draw_icon_centered(canvas, DOCK_X + 2 * step, cy, model->dock_right);
    } else {
        opsec_home_glyph_profile(canvas, DOCK_X + 2 * step, cy);
    }

    // Center: OK opens the menu. The OPSEC mark lives here, inverted.
    opsec_home_clear_cell(canvas, cx, cy);
    canvas_draw_rbox(canvas, cx, cy, DOCK_CELL, DOCK_CELL, 2);
    canvas_set_color(canvas, ColorWhite);
    opsec_ui_draw_mark(canvas, cx + 2, cy + 2);
    canvas_set_color(canvas, ColorBlack);
}

/* Locked: the dock is replaced by a single lock, keys do nothing visible */
static void opsec_home_draw_locked_badge(Canvas* canvas) {
    const int32_t step = DOCK_CELL + DOCK_GAP;
    opsec_ui_draw_surface(canvas, DOCK_X - 1, DOCK_Y - 1, 3 * step + 1, 3 * step + 1);
    const int32_t cx = DOCK_X + step;
    const int32_t cy = DOCK_Y + step;
    opsec_home_clear_cell(canvas, cx, cy);
    canvas_draw_rbox(canvas, cx, cy, DOCK_CELL, DOCK_CELL, 2);
    canvas_set_color(canvas, ColorWhite);
    opsec_home_glyph_lock(canvas, cx, cy);
    canvas_set_color(canvas, ColorBlack);
}

/* --- Layouts ------------------------------------------------------------ */

static void opsec_home_draw_dock_layout(Canvas* canvas, const OpsecHomeModel* model) {
    opsec_home_draw_clock(canvas, model, DOCK_CLOCK_X, DOCK_CLOCK_Y);

    char date[16];
    opsec_home_format_date(model, date, sizeof(date), false);
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    canvas_draw_str(canvas, DOCK_CLOCK_X, DOCK_DATE_Y, date);

    // Battery right-aligned to the left column, on the date line
    if(model->battery_known) {
        opsec_ui_set_font(canvas, OpsecUiFontMicro);
        const int32_t width = OPSEC_UI_BATTERY_WIDTH + 3 + canvas_string_width(canvas, "100%");
        opsec_home_draw_battery(canvas, model, DOCK_LEFT_EDGE - width, DOCK_DATE_Y);
    }

    opsec_home_draw_chips(canvas, model, DOCK_CLOCK_X - 1, DOCK_CHIPS_Y, DOCK_LEFT_EDGE);

    if(model->locked) {
        opsec_home_draw_locked_badge(canvas);
    } else {
        opsec_home_draw_dock(canvas, model);
    }
}

static void opsec_home_draw_focus_layout(Canvas* canvas, const OpsecHomeModel* model) {
    // Measure first to center the clock
    opsec_ui_set_font(canvas, OpsecUiFontClock);
    int32_t width = canvas_string_width(canvas, "00") * 2 + 7;
    if(model->format_12h) {
        opsec_ui_set_font(canvas, OpsecUiFontMicro);
        width += 2 + canvas_string_width(canvas, "AM");
    }
    opsec_home_draw_clock(canvas, model, (128 - width) / 2, FOCUS_CLOCK_Y);

    char date[24];
    opsec_home_format_date(model, date, sizeof(date), true);
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    canvas_draw_str_aligned(canvas, 64, FOCUS_DATE_Y, AlignCenter, AlignBottom, date);

    int32_t x = 2;
    x += opsec_home_draw_battery(canvas, model, x, FOCUS_CHIPS_Y + 7);
    if(x > 2) x += 4;

    const char* hint = model->locked ? "Locked" : "Menu";
    const size_t hint_w = opsec_ui_hint_width(canvas, hint);
    opsec_home_draw_chips(canvas, model, x, FOCUS_CHIPS_Y, 126 - hint_w - 3);

    if(model->locked) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 126, FOCUS_CHIPS_Y + 8, AlignRight, AlignBottom, hint);
    } else {
        opsec_ui_draw_hint(canvas, 126 - hint_w, FOCUS_CHIPS_Y + 8, OpsecUiGlyphOk, hint);
    }
}

void desktop_view_opsec_home_draw(Canvas* canvas, const OpsecHomeModel* model) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    // Rule under the status bar ties the bar to the home layout
    opsec_ui_draw_rule(canvas, 0, HOME_RULE_Y, 128, true);

    if(model->layout == OpsecHomeDrawLayoutFocus) {
        opsec_home_draw_focus_layout(canvas, model);
    } else {
        opsec_home_draw_dock_layout(canvas, model);
    }
}
