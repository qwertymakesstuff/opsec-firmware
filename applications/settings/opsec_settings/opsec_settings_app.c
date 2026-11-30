#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/variable_item_list.h>
#include <opsec/opsec.h>

#include "opsec_device_info.h"

typedef struct {
    Opsec* opsec;
    OpsecSettings settings;
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    VariableItemList* list;
    OpsecDeviceInfo* device_info;
    uint32_t device_info_index;
} OpsecSettingsApp;

typedef enum {
    OpsecSettingsViewList,
    OpsecSettingsViewDeviceInfo,
} OpsecSettingsView;

static const char* const on_off_text[] = {"OFF", "ON"};
static const char* const home_style_text[OpsecHomeStyleCount] = {"OPSEC", "Classic"};
static const char* const home_layout_text[OpsecHomeLayoutCount] = {"Dock", "Focus"};

static void opsec_settings_app_commit(OpsecSettingsApp* app) {
    opsec_set_settings(app->opsec, &app->settings);
}

static void opsec_settings_dark_mode_changed(VariableItem* item) {
    OpsecSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, on_off_text[index]);
    app->settings.dark_mode = index;
    opsec_settings_app_commit(app);
}

static void opsec_settings_home_style_changed(VariableItem* item) {
    OpsecSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, home_style_text[index]);
    app->settings.home_style = index;
    opsec_settings_app_commit(app);
}

static void opsec_settings_home_layout_changed(VariableItem* item) {
    OpsecSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, home_layout_text[index]);
    app->settings.home_layout = index;
    opsec_settings_app_commit(app);
}

static void opsec_settings_boot_splash_changed(VariableItem* item) {
    OpsecSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, on_off_text[index]);
    app->settings.boot_splash = index;
    opsec_settings_app_commit(app);
}

static void opsec_settings_led_cues_changed(VariableItem* item) {
    OpsecSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, on_off_text[index]);
    app->settings.led_cues = index;
    opsec_settings_app_commit(app);
    // Preview the cue style when turning cues on
    if(index) opsec_cue(app->opsec, OpsecCueConfirm);
}

static VariableItem* opsec_settings_add_toggle(
    OpsecSettingsApp* app,
    const char* label,
    bool value,
    VariableItemChangeCallback callback) {
    VariableItem* item = variable_item_list_add(app->list, label, 2, callback, app);
    variable_item_set_current_value_index(item, value ? 1 : 0);
    variable_item_set_current_value_text(item, on_off_text[value ? 1 : 0]);
    return item;
}

static uint32_t opsec_settings_exit(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

static uint32_t opsec_settings_back_to_list(void* context) {
    UNUSED(context);
    return OpsecSettingsViewList;
}

static void opsec_settings_enter_callback(void* context, uint32_t index) {
    OpsecSettingsApp* app = context;
    if(index == app->device_info_index) {
        opsec_device_info_refresh(app->device_info);
        view_dispatcher_switch_to_view(app->view_dispatcher, OpsecSettingsViewDeviceInfo);
    }
}

int32_t opsec_settings_app(void* p) {
    UNUSED(p);

    OpsecSettingsApp* app = malloc(sizeof(OpsecSettingsApp));
    app->opsec = furi_record_open(RECORD_OPSEC);
    opsec_get_settings(app->opsec, &app->settings);

    app->gui = furi_record_open(RECORD_GUI);
    app->view_dispatcher = view_dispatcher_alloc();
    app->list = variable_item_list_alloc();

    opsec_settings_add_toggle(
        app, "Dark Mode", app->settings.dark_mode, opsec_settings_dark_mode_changed);

    VariableItem* item = variable_item_list_add(
        app->list, "Home Screen", OpsecHomeStyleCount, opsec_settings_home_style_changed, app);
    variable_item_set_current_value_index(item, app->settings.home_style);
    variable_item_set_current_value_text(item, home_style_text[app->settings.home_style]);

    item = variable_item_list_add(
        app->list, "Home Layout", OpsecHomeLayoutCount, opsec_settings_home_layout_changed, app);
    variable_item_set_current_value_index(item, app->settings.home_layout);
    variable_item_set_current_value_text(item, home_layout_text[app->settings.home_layout]);

    opsec_settings_add_toggle(
        app, "Boot Splash", app->settings.boot_splash, opsec_settings_boot_splash_changed);
    opsec_settings_add_toggle(
        app, "LED Cues", app->settings.led_cues, opsec_settings_led_cues_changed);

    // Read-only status page. One value with no text: no arrows, Left/Right
    // do nothing (0 values would underflow the list's bounds checks).
    // Index = number of items added above.
    app->device_info_index = 5;
    variable_item_list_add(app->list, "Device Info", 1, NULL, app);
    variable_item_list_set_enter_callback(app->list, opsec_settings_enter_callback, app);

    app->device_info = opsec_device_info_alloc();
    View* info_view = opsec_device_info_get_view(app->device_info);
    view_set_previous_callback(info_view, opsec_settings_back_to_list);
    view_dispatcher_add_view(app->view_dispatcher, OpsecSettingsViewDeviceInfo, info_view);

    View* view = variable_item_list_get_view(app->list);
    view_set_previous_callback(view, opsec_settings_exit);
    view_dispatcher_add_view(app->view_dispatcher, OpsecSettingsViewList, view);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(app->view_dispatcher, OpsecSettingsViewList);
    view_dispatcher_run(app->view_dispatcher);

    view_dispatcher_remove_view(app->view_dispatcher, OpsecSettingsViewList);
    view_dispatcher_remove_view(app->view_dispatcher, OpsecSettingsViewDeviceInfo);
    opsec_device_info_free(app->device_info);
    variable_item_list_free(app->list);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_OPSEC);
    free(app);

    return 0;
}
