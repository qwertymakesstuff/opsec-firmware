/**
 * @file opsec.h
 * @brief OPSEC firmware service: system-wide identity settings and feedback cues.
 *
 * The OPSEC service owns the settings that shape the look and feel of the
 * firmware (dark mode, home screen style, boot splash, LED cues) and offers
 * a small API that both firmware components and external applications can
 * use to stay consistent with the OPSEC identity.
 *
 * Typical use from an application:
 * @code
 * Opsec* opsec = furi_record_open(RECORD_OPSEC);
 * opsec_cue(opsec, OpsecCueConfirm);
 * furi_record_close(RECORD_OPSEC);
 * @endcode
 */
#pragma once

#include <furi.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_OPSEC "opsec"

/** OPSEC firmware brand name */
#define OPSEC_BRAND_NAME "OPSEC"

typedef struct Opsec Opsec;

/** Home screen style */
typedef enum {
    OpsecHomeStyleOpsec, /**< OPSEC home screen (default) */
    OpsecHomeStyleClassic, /**< Original desktop with dolphin animations and progression */
    OpsecHomeStyleCount,
} OpsecHomeStyle;

/** Home screen layout (OPSEC home style only) */
typedef enum {
    OpsecHomeLayoutDock, /**< Clock, status and D-pad launcher dock (default) */
    OpsecHomeLayoutFocus, /**< Large centered clock, status line */
    OpsecHomeLayoutCount,
} OpsecHomeLayout;

/** OPSEC user settings */
typedef struct {
    bool dark_mode; /**< Light pixels on a dark field (display inversion) */
    OpsecHomeStyle home_style; /**< Home screen style */
    bool boot_splash; /**< Show the OPSEC splash on boot */
    bool led_cues; /**< Subtle RGB LED identity cues */
    OpsecHomeLayout home_layout; /**< OPSEC home layout */
} OpsecSettings;

/** Events published on the OPSEC pubsub */
typedef enum {
    OpsecEventSettingsChanged, /**< Settings were changed or reloaded */
} OpsecEventType;

typedef struct {
    OpsecEventType type;
} OpsecEvent;

/** Feedback cues. Identity cues are short, dim and green; warning and error
 * cues use restrained amber and red. All are skipped when LED cues are
 * disabled in settings. */
typedef enum {
    OpsecCueBoot, /**< Slow fade in/out, used once on boot */
    OpsecCueLock, /**< Single short dim pulse */
    OpsecCueUnlock, /**< Double short dim pulse */
    OpsecCueConfirm, /**< Single short pulse for a completed operation */
    OpsecCueActivity, /**< Very dim brief flicker for background activity */
    OpsecCueWarning, /**< Amber double pulse: needs attention */
    OpsecCueError, /**< Red short triple pulse: operation failed */
} OpsecCue;

/** Get a copy of the current settings
 *
 * @param      opsec     Opsec instance
 * @param[out] settings  destination
 */
void opsec_get_settings(Opsec* opsec, OpsecSettings* settings);

/** Apply and persist new settings. Publishes OpsecEventSettingsChanged.
 *
 * @param      opsec     Opsec instance
 * @param      settings  new settings
 */
void opsec_set_settings(Opsec* opsec, const OpsecSettings* settings);

/** Get pubsub that delivers OpsecEvent messages
 *
 * @param      opsec  Opsec instance
 *
 * @return     FuriPubSub instance
 */
FuriPubSub* opsec_get_pubsub(Opsec* opsec);

/** Play an OPSEC LED cue (no-op when LED cues are disabled)
 *
 * @param      opsec  Opsec instance
 * @param      cue    cue to play
 */
void opsec_cue(Opsec* opsec, OpsecCue cue);

/** Get OPSEC release string, e.g. "OPSEC 0.1" */
const char* opsec_get_version_string(void);

#ifdef __cplusplus
}
#endif
