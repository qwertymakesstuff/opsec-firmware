#include "desktop_view_opsec_home.h"
#include "desktop_view_opsec_home_draw.h"
#include "../helpers/pin_code.h"

#include <furi.h>
#include <furi_hal_bt.h>
#include <furi_hal_rtc.h>
#include <locale/locale.h>
#include <power/power_service/power.h>
#include <storage/storage.h>

#define OPSEC_HOME_TICK_MS 500

struct DesktopViewOpsecHome {
    View* view;
    FuriTimer* timer;

    Storage* storage;
    FuriPubSubSubscription* storage_subscription;
    Power* power;
    FuriPubSubSubscription* power_subscription;

    /* Written from pubsub callbacks, read by the refresh */
    volatile OpsecHomeSdState sd;
    volatile uint8_t battery;
    volatile bool battery_known;
    volatile bool charging;
    volatile bool pin_set;

    bool suspended;
    bool entered;

    DesktopViewOpsecHomeCallback callback;
    void* context;
};

static OpsecHomeSdState opsec_home_query_sd(Storage* storage) {
    switch(storage_sd_status(storage)) {
    case FSE_OK:
        return OpsecHomeSdOk;
    case FSE_NOT_READY:
        return OpsecHomeSdMissing;
    default:
        return OpsecHomeSdError;
    }
}

/* Blocking queries (storage, power service): desktop thread only */
static void opsec_home_query_slow_state(DesktopViewOpsecHome* home) {
    home->sd = opsec_home_query_sd(home->storage);
    home->pin_set = desktop_pin_code_is_set();

    PowerInfo info;
    power_get_info(home->power, &info);
    home->battery_known = info.gauge_is_ok;
    home->battery = info.charge;
    home->charging = info.is_charging;
}

/* Cheap, non-blocking: safe to call from the timer thread */
static void opsec_home_refresh(DesktopViewOpsecHome* home) {
    DateTime datetime;
    furi_hal_rtc_get_datetime(&datetime);
    const bool format_12h = locale_get_time_format() == LocaleTimeFormat12h;

    with_view_model(
        home->view,
        OpsecHomeModel * model,
        {
            model->hour = datetime.hour;
            model->minute = datetime.minute;
            model->day = datetime.day;
            model->month = datetime.month;
            model->year = datetime.year;
            model->weekday = datetime.weekday;
            model->format_12h = format_12h;
            model->colon_visible = model->locked || (datetime.second % 2) == 0;
            model->battery_known = home->battery_known;
            model->battery = home->battery;
            model->charging = home->charging;
            model->sd = home->sd;
            model->bt_active = furi_hal_bt_is_active();
            model->pin_set = home->pin_set;
            model->stealth = furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode);
        },
        true);
}

static void opsec_home_timer_callback(void* context) {
    opsec_home_refresh(context);
}

static void opsec_home_storage_callback(const void* message, void* context) {
    DesktopViewOpsecHome* home = context;
    const StorageEvent* event = message;
    switch(event->type) {
    case StorageEventTypeCardMount:
        home->sd = OpsecHomeSdOk;
        break;
    case StorageEventTypeCardUnmount:
        home->sd = OpsecHomeSdMissing;
        break;
    case StorageEventTypeCardMountError:
        home->sd = OpsecHomeSdError;
        break;
    default:
        break;
    }
}

static void opsec_home_power_callback(const void* message, void* context) {
    DesktopViewOpsecHome* home = context;
    const PowerEvent* event = message;
    switch(event->type) {
    case PowerEventTypeBatteryLevelChanged:
        home->battery = event->data.battery_level;
        home->battery_known = true;
        break;
    case PowerEventTypeStartCharging:
        home->charging = true;
        break;
    case PowerEventTypeStopCharging:
    case PowerEventTypeFullyCharged:
        home->charging = false;
        break;
    }
}

static void opsec_home_draw_callback(Canvas* canvas, void* model) {
    desktop_view_opsec_home_draw(canvas, model);
}

static bool opsec_home_input_callback(InputEvent* event, void* context) {
    DesktopViewOpsecHome* home = context;
    // Right short is the only key not handled by the main desktop view
    if(event->type == InputTypeShort && event->key == InputKeyRight) {
        if(home->callback) home->callback(DesktopOpsecHomeEventOpenRight, home->context);
        return true;
    }
    return false;
}

static void opsec_home_enter_callback(void* context) {
    DesktopViewOpsecHome* home = context;
    // Re-read slow-changing state on every return to the home screen
    opsec_home_query_slow_state(home);
    home->entered = true;
    opsec_home_refresh(home);
    if(!home->suspended) furi_timer_start(home->timer, furi_ms_to_ticks(OPSEC_HOME_TICK_MS));
}

static void opsec_home_exit_callback(void* context) {
    DesktopViewOpsecHome* home = context;
    home->entered = false;
    furi_timer_stop(home->timer);
}

void desktop_view_opsec_home_set_suspended(DesktopViewOpsecHome* home, bool suspended) {
    furi_check(home);
    home->suspended = suspended;
    if(suspended) {
        furi_timer_stop(home->timer);
    } else if(home->entered) {
        opsec_home_query_slow_state(home);
        opsec_home_refresh(home);
        furi_timer_start(home->timer, furi_ms_to_ticks(OPSEC_HOME_TICK_MS));
    }
}

void desktop_view_opsec_home_set_layout(DesktopViewOpsecHome* home, OpsecHomeLayout layout) {
    furi_check(home);
    with_view_model(
        home->view,
        OpsecHomeModel * model,
        {
            model->layout = (layout == OpsecHomeLayoutFocus) ? OpsecHomeDrawLayoutFocus :
                                                               OpsecHomeDrawLayoutDock;
        },
        true);
}

void desktop_view_opsec_home_set_dock(
    DesktopViewOpsecHome* home,
    const Icon* left,
    const Icon* right) {
    furi_check(home);
    with_view_model(
        home->view,
        OpsecHomeModel * model,
        {
            model->dock_left = left;
            model->dock_right = right;
        },
        true);
}

void desktop_view_opsec_home_set_locked(DesktopViewOpsecHome* home, bool locked) {
    furi_check(home);
    with_view_model(
        home->view,
        OpsecHomeModel * model,
        {
            model->locked = locked;
            if(locked) model->colon_visible = true;
        },
        true);
}

DesktopViewOpsecHome* desktop_view_opsec_home_alloc(void) {
    DesktopViewOpsecHome* home = malloc(sizeof(DesktopViewOpsecHome));

    home->view = view_alloc();
    view_allocate_model(home->view, ViewModelTypeLocking, sizeof(OpsecHomeModel));
    view_set_context(home->view, home);
    view_set_draw_callback(home->view, opsec_home_draw_callback);
    view_set_input_callback(home->view, opsec_home_input_callback);
    view_set_enter_callback(home->view, opsec_home_enter_callback);
    view_set_exit_callback(home->view, opsec_home_exit_callback);

    home->timer = furi_timer_alloc(opsec_home_timer_callback, FuriTimerTypePeriodic, home);

    home->storage = furi_record_open(RECORD_STORAGE);
    home->storage_subscription = furi_pubsub_subscribe(
        storage_get_pubsub(home->storage), opsec_home_storage_callback, home);

    home->power = furi_record_open(RECORD_POWER);
    home->power_subscription =
        furi_pubsub_subscribe(power_get_pubsub(home->power), opsec_home_power_callback, home);

    opsec_home_query_slow_state(home);

    return home;
}

void desktop_view_opsec_home_free(DesktopViewOpsecHome* home) {
    furi_check(home);
    furi_timer_stop(home->timer);
    furi_timer_free(home->timer);
    furi_pubsub_unsubscribe(power_get_pubsub(home->power), home->power_subscription);
    furi_record_close(RECORD_POWER);
    furi_pubsub_unsubscribe(storage_get_pubsub(home->storage), home->storage_subscription);
    furi_record_close(RECORD_STORAGE);
    view_free(home->view);
    free(home);
}

View* desktop_view_opsec_home_get_view(DesktopViewOpsecHome* home) {
    furi_check(home);
    return home->view;
}

void desktop_view_opsec_home_set_callback(
    DesktopViewOpsecHome* home,
    DesktopViewOpsecHomeCallback callback,
    void* context) {
    furi_check(home);
    home->callback = callback;
    home->context = context;
}
