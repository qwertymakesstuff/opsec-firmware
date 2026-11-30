#include "opsec_device_info.h"

#include <furi.h>
#include <furi_hal_bt.h>
#include <furi_hal_version.h>
#include <opsec/opsec.h>
#include <opsec/opsec_ui.h>
#include <power/power_service/power.h>
#include <storage/storage.h>

#define INFO_ROWS      6
#define INFO_VALUE_LEN 24
#define INFO_ROW_Y0    20
#define INFO_ROW_STEP  8

typedef struct {
    const char* label[INFO_ROWS];
    char value[INFO_ROWS][INFO_VALUE_LEN];
    uint8_t battery;
    bool battery_known;
    bool charging;
} OpsecDeviceInfoModel;

struct OpsecDeviceInfo {
    View* view;
};

static void opsec_device_info_draw(Canvas* canvas, void* _model) {
    OpsecDeviceInfoModel* model = _model;
    canvas_clear(canvas);
    opsec_ui_draw_header(canvas, "Device", OPSEC_BRAND_NAME);

    for(size_t i = 0; i < INFO_ROWS; i++) {
        const int32_t y = INFO_ROW_Y0 + i * INFO_ROW_STEP;
        opsec_ui_set_font(canvas, OpsecUiFontMicro);
        canvas_draw_str(canvas, 2, y, model->label[i]);
        canvas_draw_str_aligned(canvas, 126, y, AlignRight, AlignBottom, model->value[i]);
    }

    // Battery row carries a glyph between label and value
    if(model->battery_known) {
        opsec_ui_draw_battery(
            canvas, 34, INFO_ROW_Y0 + 2 * INFO_ROW_STEP - 6, model->battery, model->charging);
    }
}

void opsec_device_info_refresh(OpsecDeviceInfo* info) {
    furi_check(info);

    PowerInfo power_info;
    Power* power = furi_record_open(RECORD_POWER);
    power_get_info(power, &power_info);
    furi_record_close(RECORD_POWER);

    uint64_t total = 0, free_space = 0;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    const bool sd_ok =
        storage_sd_status(storage) == FSE_OK &&
        storage_common_fs_info(storage, STORAGE_EXT_PATH_PREFIX, &total, &free_space) == FSE_OK;
    furi_record_close(RECORD_STORAGE);

    const char* name = furi_hal_version_get_name_ptr();
    const uint8_t* mac = furi_hal_version_get_ble_mac();
    const uint32_t uptime_s = furi_get_tick() / furi_kernel_get_tick_frequency();

    with_view_model(
        info->view,
        OpsecDeviceInfoModel * model,
        {
            size_t row = 0;
            model->label[row] = "NAME";
            snprintf(model->value[row++], INFO_VALUE_LEN, "%s", name ? name : "Unknown");

            model->label[row] = "FIRMWARE";
            snprintf(model->value[row++], INFO_VALUE_LEN, "%s", opsec_get_version_string());

            model->label[row] = "BATTERY";
            model->battery_known = power_info.gauge_is_ok;
            model->battery = power_info.charge;
            model->charging = power_info.is_charging;
            if(power_info.gauge_is_ok) {
                snprintf(
                    model->value[row++],
                    INFO_VALUE_LEN,
                    "%u%% %.2fV %dC",
                    power_info.charge,
                    (double)power_info.voltage_gauge,
                    (int)power_info.temperature_gauge);
            } else {
                snprintf(model->value[row++], INFO_VALUE_LEN, "GAUGE ERROR");
            }

            model->label[row] = "SD CARD";
            if(sd_ok) {
                snprintf(
                    model->value[row++],
                    INFO_VALUE_LEN,
                    "%lu/%lu MB FREE",
                    (uint32_t)(free_space / (1024 * 1024)),
                    (uint32_t)(total / (1024 * 1024)));
            } else {
                snprintf(model->value[row++], INFO_VALUE_LEN, "NOT MOUNTED");
            }

            model->label[row] = "BLUETOOTH";
            snprintf(
                model->value[row++],
                INFO_VALUE_LEN,
                "%s %02X:%02X:%02X",
                furi_hal_bt_is_active() ? "ON" : "OFF",
                mac[2],
                mac[1],
                mac[0]);

            model->label[row] = "UPTIME";
            snprintf(
                model->value[row++],
                INFO_VALUE_LEN,
                "%luh %02lum %02lus",
                uptime_s / 3600,
                (uptime_s / 60) % 60,
                uptime_s % 60);
        },
        true);
}

OpsecDeviceInfo* opsec_device_info_alloc(void) {
    OpsecDeviceInfo* info = malloc(sizeof(OpsecDeviceInfo));
    info->view = view_alloc();
    view_allocate_model(info->view, ViewModelTypeLocking, sizeof(OpsecDeviceInfoModel));
    view_set_draw_callback(info->view, opsec_device_info_draw);
    return info;
}

void opsec_device_info_free(OpsecDeviceInfo* info) {
    furi_check(info);
    view_free(info->view);
    free(info);
}

View* opsec_device_info_get_view(OpsecDeviceInfo* info) {
    furi_check(info);
    return info->view;
}
