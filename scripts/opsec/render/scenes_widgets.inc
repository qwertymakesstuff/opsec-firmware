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
