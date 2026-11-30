#include "../../../applications/services/desktop/views/desktop_view_opsec_home_draw.c"

/* Approximation of the status bar for previews (left SD icon, right battery) */
static void preview_status_bar(Canvas* c) {
    canvas_draw_icon(c, 2, 2, &I_SDcardMounted_11x8);
    canvas_draw_icon(c, 128 - 28, 2, &I_Battery_26x8);
    canvas_draw_box(c, 128 - 26, 4, 15, 4);
}

static OpsecHomeModel home_model(void) {
    return (OpsecHomeModel){
        .hour = 14, .minute = 32, .day = 30, .month = 11, .year = 2026, .weekday = 1,
        .colon_visible = true, .sd = OpsecHomeSdOk, .bt_active = false, .pin_set = true,
        .battery_known = true, .battery = 87, .dock_left = &A_NFC_14, .dock_right = NULL};
}
static void scene_home(Canvas* c) {
    OpsecHomeModel m = home_model();
    desktop_view_opsec_home_draw(c, &m);
    preview_status_bar(c);
}
static void scene_home_alert(Canvas* c) {
    OpsecHomeModel m = home_model();
    m.sd = OpsecHomeSdError; m.bt_active = true; m.pin_set = false;
    m.battery = 7; m.format_12h = true; m.hour = 9; m.minute = 5; m.colon_visible = false;
    m.dock_left = NULL; m.dock_right = &A_Sub1ghz_14;
    desktop_view_opsec_home_draw(c, &m);
    preview_status_bar(c);
}
static void scene_home_focus(Canvas* c) {
    OpsecHomeModel m = home_model();
    m.layout = OpsecHomeDrawLayoutFocus; m.charging = true;
    desktop_view_opsec_home_draw(c, &m);
    preview_status_bar(c);
}
static void scene_home_locked(Canvas* c) {
    OpsecHomeModel m = home_model();
    m.locked = true;
    desktop_view_opsec_home_draw(c, &m);
    preview_status_bar(c);
}
