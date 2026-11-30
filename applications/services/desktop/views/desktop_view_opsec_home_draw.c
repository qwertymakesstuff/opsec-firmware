#include "desktop_view_opsec_home_draw.h"

#include <opsec/opsec_ui.h>
#include <stdio.h>

#define HOME_CLOCK_BASELINE 38
#define HOME_DATE_BASELINE  47
#define HOME_CHIPS_Y        54

static const char* const opsec_home_weekdays[] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
static const char* const opsec_home_months[] =
    {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

static void opsec_home_draw_clock(Canvas* canvas, const OpsecHomeModel* model) {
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
    const int32_t total = hh_w + colon_w + mm_w;
    const int32_t x = (128 - total) / 2;

    canvas_draw_str(canvas, x, HOME_CLOCK_BASELINE, hh);
    canvas_draw_str(canvas, x + hh_w + colon_w, HOME_CLOCK_BASELINE, mm);

    // Colon drawn as two 2x2 squares, blinks once per second
    if(model->colon_visible) {
        const int32_t cx = x + hh_w + 2;
        canvas_draw_box(canvas, cx, HOME_CLOCK_BASELINE - 15, 2, 2);
        canvas_draw_box(canvas, cx, HOME_CLOCK_BASELINE - 6, 2, 2);
    }

    if(model->format_12h) {
        opsec_ui_set_font(canvas, OpsecUiFontMicro);
        canvas_draw_str(
            canvas, x + total + 3, HOME_CLOCK_BASELINE, model->hour < 12 ? "AM" : "PM");
    }
}

static void opsec_home_draw_date(Canvas* canvas, const OpsecHomeModel* model) {
    char date[24];
    const char* weekday = (model->weekday >= 1 && model->weekday <= 7) ?
                              opsec_home_weekdays[model->weekday - 1] :
                              "---";
    const char* month =
        (model->month >= 1 && model->month <= 12) ? opsec_home_months[model->month - 1] : "---";
    snprintf(date, sizeof(date), "%s %02u %s %04u", weekday, model->day, month, model->year);

    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    canvas_draw_str_aligned(canvas, 64, HOME_DATE_BASELINE, AlignCenter, AlignBottom, date);
}

static void opsec_home_draw_status(Canvas* canvas, const OpsecHomeModel* model) {
    struct {
        const char* label;
        OpsecUiChipStyle style;
    } chips[4];
    size_t count = 0;

    switch(model->sd) {
    case OpsecHomeSdOk:
        chips[count++] = (typeof(chips[0])){"SD", OpsecUiChipOutline};
        break;
    case OpsecHomeSdMissing:
        chips[count++] = (typeof(chips[0])){"NO SD", OpsecUiChipMuted};
        break;
    case OpsecHomeSdError:
        chips[count++] = (typeof(chips[0])){"SD ERR", OpsecUiChipSolid};
        break;
    }

    // An active radio is worth attention on a security device
    chips[count++] =
        (typeof(chips[0])){"BT", model->bt_active ? OpsecUiChipSolid : OpsecUiChipMuted};
    chips[count++] =
        (typeof(chips[0])){"PIN", model->pin_set ? OpsecUiChipOutline : OpsecUiChipMuted};
    if(model->stealth) chips[count++] = (typeof(chips[0])){"MUTE", OpsecUiChipOutline};

    // Chips left, OK hint right
    int32_t x = 2;
    for(size_t i = 0; i < count; i++) {
        x += opsec_ui_draw_chip(canvas, x, HOME_CHIPS_Y, chips[i].label, chips[i].style) + 2;
    }

    const size_t hint_w = opsec_ui_hint_width(canvas, "Menu");
    opsec_ui_draw_hint(canvas, 126 - hint_w, HOME_CHIPS_Y + 8, OpsecUiGlyphOk, "Menu");
}

void desktop_view_opsec_home_draw(Canvas* canvas, const OpsecHomeModel* model) {
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    // Rule under the status bar ties the bar to the home layout
    opsec_ui_draw_rule(canvas, 0, 11, 128, true);

    opsec_home_draw_clock(canvas, model);
    opsec_home_draw_date(canvas, model);
    opsec_home_draw_status(canvas, model);
}
