#include "opsec_i.h"
#include "opsec_splash.h"
#include "opsec_version.h"

#include <furi_hal_rtc.h>
#include <gui/gui_i.h>
#include <notification/notification_messages.h>

#define TAG "OpsecSrv"

/* --- LED cues ----------------------------------------------------------
 * Identity cues are always green, always dim and always short. Values are
 * further scaled by the user's LED brightness setting.
 */

#define OPSEC_LED(level) {.type = NotificationMessageTypeLedGreen, .data.led.value = (level)}
#define OPSEC_DELAY(ms)  {.type = NotificationMessageTypeDelay, .data.delay.length = (ms)}

static const NotificationMessage opsec_led_off = OPSEC_LED(0x00);

static const NotificationMessage opsec_led_fade[] = {
    OPSEC_LED(0x04),
    OPSEC_LED(0x0C),
    OPSEC_LED(0x18),
    OPSEC_LED(0x28),
    OPSEC_LED(0x38),
    OPSEC_LED(0x40),
};

static const NotificationMessage opsec_led_dim = OPSEC_LED(0x30);
static const NotificationMessage opsec_led_low = OPSEC_LED(0x10);
static const NotificationMessage opsec_delay_20 = OPSEC_DELAY(20);
static const NotificationMessage opsec_delay_60 = OPSEC_DELAY(60);
static const NotificationMessage opsec_delay_90 = OPSEC_DELAY(90);

static const NotificationSequence opsec_sequence_boot = {
    &opsec_led_fade[0],
    &opsec_delay_60,
    &opsec_led_fade[1],
    &opsec_delay_60,
    &opsec_led_fade[2],
    &opsec_delay_60,
    &opsec_led_fade[3],
    &opsec_delay_60,
    &opsec_led_fade[4],
    &opsec_delay_60,
    &opsec_led_fade[5],
    &opsec_delay_90,
    &opsec_delay_90,
    &opsec_led_fade[4],
    &opsec_delay_60,
    &opsec_led_fade[3],
    &opsec_delay_60,
    &opsec_led_fade[2],
    &opsec_delay_60,
    &opsec_led_fade[1],
    &opsec_delay_60,
    &opsec_led_fade[0],
    &opsec_delay_60,
    &opsec_led_off,
    NULL,
};

static const NotificationSequence opsec_sequence_lock = {
    &opsec_led_dim,
    &opsec_delay_60,
    &opsec_led_off,
    NULL,
};

static const NotificationSequence opsec_sequence_unlock = {
    &opsec_led_dim,
    &opsec_delay_60,
    &opsec_led_off,
    &opsec_delay_60,
    &opsec_led_dim,
    &opsec_delay_60,
    &opsec_led_off,
    NULL,
};

static const NotificationSequence opsec_sequence_confirm = {
    &opsec_led_fade[5],
    &opsec_delay_90,
    &opsec_led_off,
    NULL,
};

#define OPSEC_LED_RED(level) {.type = NotificationMessageTypeLedRed, .data.led.value = (level)}

static const NotificationMessage opsec_led_red_dim = OPSEC_LED_RED(0x40);
static const NotificationMessage opsec_led_red_off = OPSEC_LED_RED(0x00);
static const NotificationMessage opsec_led_amber_green = OPSEC_LED(0x14);

static const NotificationSequence opsec_sequence_warning = {
    &opsec_led_red_dim,
    &opsec_led_amber_green,
    &opsec_delay_90,
    &opsec_led_red_off,
    &opsec_led_off,
    &opsec_delay_90,
    &opsec_led_red_dim,
    &opsec_led_amber_green,
    &opsec_delay_90,
    &opsec_led_red_off,
    &opsec_led_off,
    NULL,
};

static const NotificationSequence opsec_sequence_error = {
    &opsec_led_red_dim,
    &opsec_delay_60,
    &opsec_led_red_off,
    &opsec_delay_60,
    &opsec_led_red_dim,
    &opsec_delay_60,
    &opsec_led_red_off,
    &opsec_delay_60,
    &opsec_led_red_dim,
    &opsec_delay_60,
    &opsec_led_red_off,
    NULL,
};

static const NotificationSequence opsec_sequence_activity = {
    &opsec_led_low,
    &opsec_delay_20,
    &opsec_led_off,
    NULL,
};

/* --- API ----------------------------------------------------------------- */

void opsec_get_settings(Opsec* opsec, OpsecSettings* settings) {
    furi_check(opsec);
    furi_check(settings);
    furi_check(furi_mutex_acquire(opsec->mutex, FuriWaitForever) == FuriStatusOk);
    *settings = opsec->settings;
    furi_mutex_release(opsec->mutex);
}

static void opsec_apply(Opsec* opsec) {
    OpsecSettings settings;
    opsec_get_settings(opsec, &settings);
    gui_set_inverted(opsec->gui, settings.dark_mode);

    OpsecEvent event = {.type = OpsecEventSettingsChanged};
    furi_pubsub_publish(opsec->pubsub, &event);
}

void opsec_set_settings(Opsec* opsec, const OpsecSettings* settings) {
    furi_check(opsec);
    furi_check(settings);

    furi_check(furi_mutex_acquire(opsec->mutex, FuriWaitForever) == FuriStatusOk);
    opsec->settings = *settings;
    furi_mutex_release(opsec->mutex);

    opsec_settings_save(settings);
    opsec_apply(opsec);
}

FuriPubSub* opsec_get_pubsub(Opsec* opsec) {
    furi_check(opsec);
    return opsec->pubsub;
}

void opsec_cue(Opsec* opsec, OpsecCue cue) {
    furi_check(opsec);

    OpsecSettings settings;
    opsec_get_settings(opsec, &settings);
    if(!settings.led_cues || !opsec->notification) return;

    const NotificationSequence* sequence = NULL;
    switch(cue) {
    case OpsecCueBoot:
        sequence = &opsec_sequence_boot;
        break;
    case OpsecCueLock:
        sequence = &opsec_sequence_lock;
        break;
    case OpsecCueUnlock:
        sequence = &opsec_sequence_unlock;
        break;
    case OpsecCueConfirm:
        sequence = &opsec_sequence_confirm;
        break;
    case OpsecCueActivity:
        sequence = &opsec_sequence_activity;
        break;
    case OpsecCueWarning:
        sequence = &opsec_sequence_warning;
        break;
    case OpsecCueError:
        sequence = &opsec_sequence_error;
        break;
    }

    if(sequence) notification_message(opsec->notification, sequence);
}

const char* opsec_get_version_string(void) {
    return OPSEC_BRAND_NAME " " OPSEC_VERSION;
}

/* --- Service ------------------------------------------------------------- */

static void opsec_storage_callback(const void* message, void* context) {
    Opsec* opsec = context;
    const StorageEvent* event = message;
    if(event->type == StorageEventTypeCardMount) {
        furi_thread_flags_set(opsec->thread_id, OPSEC_FLAG_RELOAD);
    }
}

static void opsec_reload(Opsec* opsec) {
    OpsecSettings settings;
    opsec_settings_default(&settings);
    opsec_settings_load(&settings);

    furi_check(furi_mutex_acquire(opsec->mutex, FuriWaitForever) == FuriStatusOk);
    opsec->settings = settings;
    furi_mutex_release(opsec->mutex);

    opsec_apply(opsec);
}

static Opsec* opsec_alloc(void) {
    Opsec* opsec = malloc(sizeof(Opsec));
    opsec->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    opsec->pubsub = furi_pubsub_alloc();
    opsec->thread_id = furi_thread_get_current_id();
    opsec_settings_default(&opsec->settings);
    opsec->gui = furi_record_open(RECORD_GUI);
    return opsec;
}

int32_t opsec_srv(void* p) {
    UNUSED(p);

    Opsec* opsec = opsec_alloc();

    if(furi_hal_rtc_get_boot_mode() != FuriHalRtcBootModeNormal) {
        // Keep the record available with defaults, skip storage and splash
        FURI_LOG_W(TAG, "Special boot mode, running with defaults");
        furi_record_create(RECORD_OPSEC, opsec);
        furi_thread_suspend(furi_thread_get_current_id());
        return 0;
    }

    opsec->notification = furi_record_open(RECORD_NOTIFICATION);
    opsec->storage = furi_record_open(RECORD_STORAGE);

    opsec_reload(opsec);
    opsec->storage_subscription =
        furi_pubsub_subscribe(storage_get_pubsub(opsec->storage), opsec_storage_callback, opsec);

    furi_record_create(RECORD_OPSEC, opsec);

    OpsecSettings settings;
    opsec_get_settings(opsec, &settings);
    if(settings.boot_splash) {
        opsec_cue(opsec, OpsecCueBoot);
        opsec_splash_run(opsec->gui);
    }

    FURI_LOG_I(TAG, "%s ready", opsec_get_version_string());

    while(true) {
        uint32_t flags = furi_thread_flags_wait(OPSEC_FLAG_ALL, FuriFlagWaitAny, FuriWaitForever);
        if(flags & FuriFlagError) continue;
        if(flags & OPSEC_FLAG_RELOAD) {
            opsec_reload(opsec);
        }
    }

    return 0;
}
