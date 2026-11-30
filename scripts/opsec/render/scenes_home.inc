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
        .colon_visible = true, .sd = OpsecHomeSdOk, .bt_active = false, .pin_set = true};
}
static void scene_home(Canvas* c) {
    OpsecHomeModel m = home_model();
    desktop_view_opsec_home_draw(c, &m);
    preview_status_bar(c);
}
static void scene_home_alert(Canvas* c) {
    OpsecHomeModel m = home_model();
    m.sd = OpsecHomeSdMissing; m.bt_active = true; m.pin_set = false; m.stealth = true;
    m.format_12h = true; m.hour = 9; m.minute = 5; m.colon_visible = false;
    desktop_view_opsec_home_draw(c, &m);
    preview_status_bar(c);
}
