/* Scenes rendered by the host renderer */
#include "scenes_fonts.inc"
#include "scenes_home.inc"
#include "scenes_widgets.inc"
#include "scenes_audit.inc"

static void scene_components(Canvas* canvas) {
    opsec_ui_draw_header(canvas, "Components", "03/11");
    size_t x = 2;
    x += opsec_ui_draw_chip(canvas, x, 15, "SD", OpsecUiChipOutline) + 2;
    x += opsec_ui_draw_chip(canvas, x, 15, "BT", OpsecUiChipSolid) + 2;
    x += opsec_ui_draw_chip(canvas, x, 15, "USB", OpsecUiChipMuted) + 2;
    opsec_ui_draw_selection(canvas, 0, 27, 123, 12);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 4, 36, "Selected row");
    canvas_set_color(canvas, ColorBlack);
    opsec_ui_draw_meter(canvas, 4, 43, 60, 40, 100);
    x = 2;
    x += opsec_ui_draw_hint(canvas, x, 62, OpsecUiGlyphOk, "Open") + 6;
    x += opsec_ui_draw_hint(canvas, x, 62, OpsecUiGlyphLeft, NULL) + 1;
    x += opsec_ui_draw_hint(canvas, x, 62, OpsecUiGlyphRight, "Fav") + 6;
    x += opsec_ui_draw_hint(canvas, x, 62, OpsecUiGlyphBack, "Exit") + 6;
    opsec_ui_draw_scrollbar(canvas, 128, 12, 52, 2, 11);
}

static const struct {
    const char* name;
    uint32_t tick;
    SceneDraw draw;
} scenes[] = {
    {"components", 0, scene_components},
    {"home", 0, scene_home},
    {"home_alert", 0, scene_home_alert},
    {"home_focus", 0, scene_home_focus},
    {"home_locked", 0, scene_home_locked},
    {"launcher_top", 0, scene_launcher_top},
    {"launcher_mid", 0, scene_launcher_mid},
    {"submenu", 0, scene_submenu},
    {"varlist", 0, scene_varlist},
    {"dialog", 0, scene_dialog},
    {"buttons", 0, scene_buttons},
    {"iconset", 0, scene_iconset},
    {"lock_menu", 0, scene_lock_menu},
    {"lock_shutter", 0, scene_lock_shutter},
    {"lock_hint", 0, scene_lock_hint},
    {"pop_saved", 0, scene_pop_saved},
    {"pop_deleted", 0, scene_pop_deleted},
    {"pop_success", 0, scene_pop_success},
    {"pop_reading", 0, scene_pop_reading},
    {"pop_error", 0, scene_pop_error},
    {"loading", 0, scene_loading},
    {"archive", 0, scene_archive},
    {"statusbar", 0, scene_statusbar},
    {"device_info", 0, scene_device_info},
    {"audit_scan_hf", 0, scene_audit_scan_hf},
    {"audit_scan_lf", 0, scene_audit_scan_lf},
    {"audit_classic", 0, scene_audit_classic},
    {"audit_em", 0, scene_audit_em},
    {"audit_desfire", 0, scene_audit_desfire},
    {"splash_1", 180, splash_at},
    {"splash_2", 560, splash_at},
    {"splash_3", 1400, splash_at},
    {"fonts_small", 0, scene_fonts_small},
    {"fonts_clock", 0, scene_fonts_clock},
};
