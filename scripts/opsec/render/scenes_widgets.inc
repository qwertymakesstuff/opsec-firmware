#include "../../../applications/services/gui/modules/menu.c"

static const struct { const char* label; const Icon* icon; } launcher_items[] = {
    {"Sub-GHz", &A_Sub1ghz_14}, {"125 kHz RFID", &A_125khz_14}, {"NFC", &A_NFC_14},
    {"Infrared", &A_Infrared_14}, {"GPIO", &A_GPIO_14}, {"iButton", &A_iButton_14},
    {"Bad USB", &A_BadUsb_14}, {"U2F", &A_U2F_14}, {"Apps", &A_Plugins_14},
    {"Settings", &A_Settings_14},
};

static void launcher_at(Canvas* c, size_t pos) {
    MenuModel m;
    MenuItemArray_init(m.items);
    for(size_t i = 0; i < COUNT_OF(launcher_items); i++) {
        MenuItem it = {.label = launcher_items[i].label,
                       .icon = icon_animation_alloc(launcher_items[i].icon)};
        MenuItemArray_push_back(m.items, it);
    }
    m.position = pos;
    menu_draw_callback(c, &m);
}
static void scene_launcher_top(Canvas* c) { launcher_at(c, 0); }
static void scene_launcher_mid(Canvas* c) { launcher_at(c, 4); }

#include "../../../applications/services/gui/modules/submenu.c"
#include "../../../applications/services/gui/modules/variable_item_list.c"

static void scene_submenu(Canvas* c) {
    SubmenuModel m;
    SubmenuItemArray_init(m.items);
    const char* labels[] = {"Read", "Saved", "Add Manually", "Extra Actions", "Debug"};
    for(size_t i = 0; i < COUNT_OF(labels); i++) {
        SubmenuItem* it = SubmenuItemArray_push_new(m.items);
        furi_string_set_str(it->label, labels[i]);
    }
    m.header = furi_string_alloc_set_str("NFC");
    m.position = 1;
    m.window_position = 0;
    submenu_view_draw_callback(c, &m);
}

static void scene_varlist(Canvas* c) {
    VariableItemListModel m;
    VariableItemArray_init(m.items);
    struct { const char* l; const char* v; uint8_t idx; uint8_t n; } rows[] = {
        {"Dark Mode", "ON", 1, 2}, {"Home Screen", "OPSEC", 0, 2},
        {"Boot Splash", "ON", 1, 2}, {"LED Cues", "OFF", 0, 2}, {"Brightness", "75%", 2, 5}};
    for(size_t i = 0; i < COUNT_OF(rows); i++) {
        VariableItem it = {.label = rows[i].l, .current_value_index = rows[i].idx,
                           .current_value_text = furi_string_alloc_set_str(rows[i].v),
                           .values_count = rows[i].n};
        VariableItemArray_push_back(m.items, it);
    }
    m.position = 1;
    m.window_position = 0;
    variable_item_list_draw_callback(c, &m);
}

static void scene_dialog(Canvas* c) {
    canvas_set_font(c, FontPrimary);
    canvas_draw_str_aligned(c, 64, 2, AlignCenter, AlignTop, "Delete key?");
    canvas_set_font(c, FontSecondary);
    elements_multiline_text_aligned(c, 64, 18, AlignCenter, AlignTop, "Office_Badge\nUID: 04 A2 19 7C");
    elements_button_left(c, "Cancel");
    elements_button_right(c, "Delete");
}
static void scene_buttons(Canvas* c) {
    canvas_set_font(c, FontSecondary);
    elements_multiline_text(c, 2, 10, "Emulating\nWaiting for reader...");
    elements_progress_bar_with_text(c, 2, 28, 124, 0.42f, "42%");
    elements_button_center(c, "Stop");
}

#include <gui/icon_i.h>
#include <gui/icon_animation_i.h>

/* Row 1-2: frame 1 of every icon. Row 3-4: frame 2 (motion) */
static void scene_iconset(Canvas* c) {
    const Icon* icons[] = {&A_Sub1ghz_14, &A_125khz_14, &A_NFC_14, &A_Infrared_14,
                           &A_GPIO_14, &A_iButton_14, &A_BadUsb_14, &A_U2F_14,
                           &A_Plugins_14, &A_Settings_14, &A_FileManager_14, &A_Debug_14};
    for(size_t pass = 0; pass < 2; pass++) {
        for(size_t i = 0; i < COUNT_OF(icons); i++) {
            IconAnimation* a = icon_animation_alloc(icons[i]);
            a->frame = (pass && icons[i]->frame_count > 1) ? 1 : 0;
            canvas_draw_icon_animation(c, 4 + (i % 6) * 21, 1 + (i / 6) * 16 + pass * 33, a);
        }
    }
}

#define STATUS_BAR_Y_SHIFT 13
typedef enum {
    DesktopLockMenuIndexLock,
    DesktopLockMenuIndexStealth,
    DesktopLockMenuIndexDummy,
    DesktopLockMenuIndexTotalCount
} DesktopLockMenuIndex;
typedef struct {
    uint8_t idx;
    bool dummy_mode;
    bool stealth_mode;
} DesktopLockMenuViewModel;
extern const uint8_t u8g2_font_4x6_tr[];
#include "out/lock_menu_draw.inc"
static void scene_lock_menu(Canvas* c) {
    DesktopLockMenuViewModel m = {.idx = 0, .stealth_mode = true};
    desktop_lock_menu_draw_callback(c, &m);
    preview_status_bar(c);
}

#include "../../../applications/services/opsec/opsec_splash.c"
static void splash_at(Canvas* c) {
    OpsecSplash s = {.start = 0};
    opsec_splash_draw_callback(c, &s);
}

#define DOOR_OFFSET_START (-55)
#define DOOR_OFFSET_END   (0)
typedef enum {
    DesktopViewLockedStateUnlocked,
    DesktopViewLockedStateLocked,
    DesktopViewLockedStateDoorsClosing,
    DesktopViewLockedStateLockedHintShown,
    DesktopViewLockedStateUnlockedHintShown
} DesktopViewLockedState;
typedef struct {
    bool pin_locked;
    int8_t door_offset;
    DesktopViewLockedState view_state;
} DesktopViewLockedModel;
#include "out/locked_draw.inc"
static void locked_state(Canvas* c, DesktopViewLockedState st, int8_t offset) {
    OpsecHomeModel h = home_model();
    h.locked = true;
    desktop_view_opsec_home_draw(c, &h);
    preview_status_bar(c);
    DesktopViewLockedModel m = {.door_offset = offset, .view_state = st};
    desktop_view_locked_draw(c, &m);
}
static void scene_lock_shutter(Canvas* c) { locked_state(c, DesktopViewLockedStateDoorsClosing, -25); }
static void scene_lock_hint(Canvas* c) { locked_state(c, DesktopViewLockedStateLockedHintShown, 0); }
