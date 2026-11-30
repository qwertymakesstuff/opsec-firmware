#include "opsec_settings.h"

#include <saved_struct.h>
#include <storage/storage.h>

#define TAG "OpsecSettings"

#define OPSEC_SETTINGS_PATH  INT_PATH(OPSEC_SETTINGS_FILE_NAME)
#define OPSEC_SETTINGS_MAGIC (0x0A)
#define OPSEC_SETTINGS_VER   (1)

/** On-disk layout, fixed size and independent of enum/bool ABI */
typedef struct {
    uint8_t dark_mode;
    uint8_t home_style;
    uint8_t boot_splash;
    uint8_t led_cues;
    uint8_t home_layout; // added in 0.2, was reserved (0 = Dock)
    uint8_t reserved[11];
} OpsecSettingsFile;

static_assert(sizeof(OpsecSettingsFile) == 16, "OpsecSettingsFile layout changed");

void opsec_settings_default(OpsecSettings* settings) {
    furi_check(settings);
    settings->dark_mode = true;
    settings->home_style = OpsecHomeStyleOpsec;
    settings->boot_splash = true;
    settings->led_cues = true;
    settings->home_layout = OpsecHomeLayoutDock;
}

bool opsec_settings_load(OpsecSettings* settings) {
    furi_check(settings);

    OpsecSettingsFile file = {0};
    bool success = saved_struct_load(
        OPSEC_SETTINGS_PATH, &file, sizeof(file), OPSEC_SETTINGS_MAGIC, OPSEC_SETTINGS_VER);

    if(success) {
        settings->dark_mode = !!file.dark_mode;
        settings->home_style = file.home_style < OpsecHomeStyleCount ? file.home_style :
                                                                       OpsecHomeStyleOpsec;
        settings->boot_splash = !!file.boot_splash;
        settings->led_cues = !!file.led_cues;
        settings->home_layout = file.home_layout < OpsecHomeLayoutCount ? file.home_layout :
                                                                          OpsecHomeLayoutDock;
    } else {
        FURI_LOG_I(TAG, "No saved settings, using defaults");
    }

    return success;
}

bool opsec_settings_save(const OpsecSettings* settings) {
    furi_check(settings);

    OpsecSettingsFile file = {
        .dark_mode = settings->dark_mode,
        .home_style = settings->home_style,
        .boot_splash = settings->boot_splash,
        .led_cues = settings->led_cues,
        .home_layout = settings->home_layout,
    };

    bool success = saved_struct_save(
        OPSEC_SETTINGS_PATH, &file, sizeof(file), OPSEC_SETTINGS_MAGIC, OPSEC_SETTINGS_VER);
    if(!success) FURI_LOG_E(TAG, "Failed to save settings");
    return success;
}
