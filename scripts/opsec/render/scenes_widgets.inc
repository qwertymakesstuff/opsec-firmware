#include "../../../applications/services/gui/modules/menu.c"

static const struct { const char* label; const Icon* icon; } launcher_items[] = {
    {"Access Audit", &A_AccessAudit_14}, {"Sub-GHz", &A_Sub1ghz_14}, {"NFC", &A_NFC_14}, {"125 kHz RFID", &A_125khz_14},
    {"iButton", &A_iButton_14}, {"Infrared", &A_Infrared_14}, {"GPIO", &A_GPIO_14},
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

/* Popup / dialog reproductions of real app scenes (positions copied) */
static void popup_like(
    Canvas* c, const Icon* icon, int32_t ix, int32_t iy,
    const char* header, int32_t hx, int32_t hy, Align hh, Align hv,
    const char* text, int32_t tx, int32_t ty, Align th, Align tv) {
    if(icon) canvas_draw_icon(c, ix, iy, icon);
    if(header) {
        canvas_set_font(c, FontPrimary);
        elements_multiline_text_aligned(c, hx, hy, hh, hv, header);
    }
    if(text) {
        canvas_set_font(c, FontSecondary);
        elements_multiline_text_aligned(c, tx, ty, th, tv, text);
    }
}
static void scene_pop_saved(Canvas* c) {
    popup_like(c, &I_DolphinSaved_92x58, 36, 5, "Saved", 15, 19, AlignLeft, AlignBottom, NULL, 0, 0, AlignLeft, AlignTop);
}
static void scene_pop_deleted(Canvas* c) {
    popup_like(c, &I_DolphinMafia_119x62, 0, 2, "Deleted", 80, 19, AlignLeft, AlignBottom, NULL, 0, 0, AlignLeft, AlignTop);
}
static void scene_pop_success(Canvas* c) {
    popup_like(c, &I_DolphinSuccess_91x55, 0, 9, "Success!", 75, 10, AlignLeft, AlignTop, NULL, 0, 0, AlignLeft, AlignTop);
}
static void scene_pop_reading(Canvas* c) {
    popup_like(c, &I_DolphinWait_59x54, 0, 10, "Reading", 95, 26, AlignCenter, AlignBottom, "Connect key\nwith pogo pins", 95, 30, AlignCenter, AlignTop);
}
static void scene_pop_error(Canvas* c) {
    popup_like(c, &I_WarningDolphinFlip_45x42, 83, 22, "Application Error", 64, 3, AlignCenter, AlignTop, "Missing\nresources", 3, 26, AlignLeft, AlignTop);
    elements_button_left(c, "Back");
}
static void scene_loading(Canvas* c) {
    IconAnimation* a = icon_animation_alloc(&A_Loading_24);
    canvas_draw_icon_animation(c, 52, 20, a);
    a->frame = 3;
    canvas_draw_icon_animation(c, 90, 20, a);
}

typedef enum { ArchiveTabFavorites, ArchiveTabA, ArchiveTabB, ArchiveTabC, ArchiveTabD, ArchiveTabE, ArchiveTabF, ArchiveTabTotal } ArchiveTabEnum;
static const char* ArchiveTabNames[] = {"Favorites", "iButton", "NFC", "Sub-GHz", "RFID LF", "Infrared", "Browser"};
typedef struct { uint8_t tab_idx; bool move_fav; } ArchiveBrowserViewModel;
#include "out/archive_header.inc"
static void scene_archive(Canvas* c) {
    ArchiveBrowserViewModel m = {.tab_idx = 2};
    archive_render_status_bar(c, &m);
    const char* files[] = {"Office_Badge", "Hotel_Room_412", "Transit_Card", "Gym_Locker"};
    for(int i = 0; i < 4; i++) {
        canvas_set_color(c, ColorBlack);
        if(i == 1) { canvas_draw_rbox(c, 0, 15 + i * 12, 122, 12, 2); canvas_set_color(c, ColorWhite); }
        canvas_draw_icon(c, 2, 16 + i * 12, &I_Nfc_10px);
        canvas_set_font(c, FontSecondary);
        canvas_draw_str(c, 15, 24 + i * 12, files[i]);
    }
    canvas_set_color(c, ColorBlack);
    elements_scrollbar_pos(c, 126, 15, 49, 1, 9);
}

static void scene_statusbar(Canvas* c) {
    const Icon* left[] = {&I_SDcardMounted_11x8, &I_SDcardFail_11x8, &I_Bluetooth_Idle_5x8,
                          &I_Bluetooth_Connected_16x8, &I_Muted_8x8, &I_Rpc_active_7x8,
                          &I_GameMode_11x8, &I_Hidden_window_9x8, &I_Lock_7x8};
    int32_t x = 2;
    for(size_t i = 0; i < COUNT_OF(left); i++) {
        canvas_draw_icon(c, x, 2, left[i]);
        x += icon_get_width(left[i]) + 2;
    }
    for(int32_t d = 0; d < 128; d += 2) canvas_draw_dot(c, d, 11);
    canvas_draw_icon(c, 128 - 28, 20, &I_Battery_26x8);
    canvas_draw_box(c, 128 - 26, 22, 15, 4);
    canvas_set_font(c, FontSecondary);
    canvas_draw_str(c, 2, 28, "Status icons, 1:1");
}

#include <gui/view.h>
#include <opsec/opsec.h>
#include "out/device_info.inc"
static void scene_device_info(Canvas* c) {
    OpsecDeviceInfoModel m = {.battery = 87, .battery_known = true};
    const char* labels[] = {"NAME", "FIRMWARE", "BATTERY", "SD CARD", "BLUETOOTH", "UPTIME"};
    const char* values[] = {"Ulumu", "OPSEC 0.2.0", "87% 4.02V 28C", "29812/30436 MB FREE",
                            "OFF 3A:91:4C", "2h 14m 09s"};
    for(int i = 0; i < 6; i++) {
        m.label[i] = labels[i];
        snprintf(m.value[i], sizeof(m.value[i]), "%s", values[i]);
    }
    opsec_device_info_draw(c, &m);
}
