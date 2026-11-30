#include "opsec_splash.h"
#include "opsec_version.h"
#include "opsec_ui.h"

#include <furi.h>
#include <assets_icons.h>

#define OPSEC_SPLASH_FRAME_MS    33
#define OPSEC_SPLASH_REVEAL_MS   360
#define OPSEC_SPLASH_RULE_START  300
#define OPSEC_SPLASH_RULE_MS     520
#define OPSEC_SPLASH_DURATION_MS 1500

#define OPSEC_WORDMARK_W 67
#define OPSEC_WORDMARK_H 11
#define OPSEC_WORDMARK_X ((128 - OPSEC_WORDMARK_W) / 2)
#define OPSEC_WORDMARK_Y 22

typedef struct {
    uint32_t start;
} OpsecSplash;

/* Ease-out cubic on 0..1000 */
static uint32_t opsec_splash_ease(uint32_t t) {
    if(t >= 1000) return 1000;
    uint32_t inv = 1000 - t;
    return 1000 - (inv * inv / 1000) * inv / 1000;
}

static uint32_t opsec_splash_progress(uint32_t elapsed, uint32_t start, uint32_t length) {
    if(elapsed <= start) return 0;
    return opsec_splash_ease(((elapsed - start) * 1000) / length);
}

static void opsec_splash_draw_callback(Canvas* canvas, void* context) {
    OpsecSplash* splash = context;
    uint32_t elapsed = furi_get_tick() - splash->start;

    canvas_clear(canvas);

    // Wordmark, revealed left to right
    uint32_t reveal = opsec_splash_progress(elapsed, 0, OPSEC_SPLASH_REVEAL_MS);
    uint32_t reveal_w = (OPSEC_WORDMARK_W * reveal) / 1000;
    canvas_draw_icon(canvas, OPSEC_WORDMARK_X, OPSEC_WORDMARK_Y, &I_OpsecWordmark_67x11);
    if(reveal_w < OPSEC_WORDMARK_W) {
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(
            canvas,
            OPSEC_WORDMARK_X + reveal_w,
            OPSEC_WORDMARK_Y,
            OPSEC_WORDMARK_W - reveal_w,
            OPSEC_WORDMARK_H);
        canvas_set_color(canvas, ColorBlack);
        // Leading edge
        canvas_draw_line(
            canvas,
            OPSEC_WORDMARK_X + reveal_w,
            OPSEC_WORDMARK_Y - 2,
            OPSEC_WORDMARK_X + reveal_w,
            OPSEC_WORDMARK_Y + OPSEC_WORDMARK_H + 1);
    }

    // Rule grows outward from the center
    uint32_t rule = opsec_splash_progress(elapsed, OPSEC_SPLASH_RULE_START, OPSEC_SPLASH_RULE_MS);
    uint32_t half = ((OPSEC_WORDMARK_W / 2) * rule) / 1000;
    if(half) {
        canvas_draw_line(canvas, 64 - half, 38, 63 + half, 38);
    }

    // Version, appears once the rule is complete
    if(rule >= 1000) {
        canvas_set_font(canvas, FontKeyboard);
        canvas_draw_str_aligned(canvas, 64, 50, AlignCenter, AlignBottom, "v" OPSEC_VERSION);
    }
}

void opsec_splash_run(Gui* gui) {
    furi_check(gui);

    OpsecSplash splash = {.start = furi_get_tick()};

    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, opsec_splash_draw_callback, &splash);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    while(furi_get_tick() - splash.start < furi_ms_to_ticks(OPSEC_SPLASH_DURATION_MS)) {
        view_port_update(view_port);
        furi_delay_ms(OPSEC_SPLASH_FRAME_MS);
    }

    view_port_enabled_set(view_port, false);
    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
}
