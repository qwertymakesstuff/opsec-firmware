#pragma once

#include "opsec.h"
#include "opsec_settings.h"

#include <gui/gui.h>
#include <notification/notification_app.h>
#include <storage/storage.h>

#define OPSEC_FLAG_RELOAD (1UL << 0)
#define OPSEC_FLAG_ALL    (OPSEC_FLAG_RELOAD)

struct Opsec {
    FuriMutex* mutex;
    OpsecSettings settings;
    FuriPubSub* pubsub;
    FuriThreadId thread_id;

    Gui* gui;
    NotificationApp* notification;
    Storage* storage;
    FuriPubSubSubscription* storage_subscription;
};
