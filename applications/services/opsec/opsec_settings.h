#pragma once

#include "opsec.h"

#define OPSEC_SETTINGS_FILE_NAME ".opsec.settings"

/** Fill settings with OPSEC defaults */
void opsec_settings_default(OpsecSettings* settings);

/** Load settings from internal storage
 *
 * @return     true on success, settings untouched on failure
 */
bool opsec_settings_load(OpsecSettings* settings);

/** Save settings to internal storage */
bool opsec_settings_save(const OpsecSettings* settings);
