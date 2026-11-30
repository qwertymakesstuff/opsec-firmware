#pragma once

#include <gui/view.h>

typedef struct OpsecDeviceInfo OpsecDeviceInfo;

OpsecDeviceInfo* opsec_device_info_alloc(void);
void opsec_device_info_free(OpsecDeviceInfo* info);
View* opsec_device_info_get_view(OpsecDeviceInfo* info);

/** Collect fresh values (blocking calls into services; app thread only) */
void opsec_device_info_refresh(OpsecDeviceInfo* info);
