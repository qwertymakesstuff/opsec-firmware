#pragma once

#include <gui/view.h>
#include "desktop_events.h"

typedef struct DesktopViewOpsecHome DesktopViewOpsecHome;

typedef void (*DesktopViewOpsecHomeCallback)(DesktopEvent event, void* context);

DesktopViewOpsecHome* desktop_view_opsec_home_alloc(void);

void desktop_view_opsec_home_free(DesktopViewOpsecHome* home);

View* desktop_view_opsec_home_get_view(DesktopViewOpsecHome* home);

void desktop_view_opsec_home_set_callback(
    DesktopViewOpsecHome* home,
    DesktopViewOpsecHomeCallback callback,
    void* context);

/** Stop periodic refresh while an application is in the foreground */
void desktop_view_opsec_home_set_suspended(DesktopViewOpsecHome* home, bool suspended);
