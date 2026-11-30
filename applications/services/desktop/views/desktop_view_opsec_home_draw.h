#pragma once

#include <gui/canvas.h>
#include <gui/icon.h>

typedef enum {
    OpsecHomeSdOk,
    OpsecHomeSdMissing,
    OpsecHomeSdError,
} OpsecHomeSdState;

/* Matches OpsecHomeLayout, kept local so the draw code has no service deps */
typedef enum {
    OpsecHomeDrawLayoutDock,
    OpsecHomeDrawLayoutFocus,
} OpsecHomeDrawLayout;

/** Everything the OPSEC home screen shows. Pure data so the draw routine
 * can be rendered on a host for design review. */
typedef struct {
    uint8_t hour; /**< 0..23 */
    uint8_t minute;
    uint8_t day; /**< 1..31 */
    uint8_t month; /**< 1..12 */
    uint16_t year;
    uint8_t weekday; /**< 1..7, Monday = 1 */
    bool format_12h;
    bool colon_visible; /**< toggled every second */

    bool battery_known;
    uint8_t battery; /**< 0..100 */
    bool charging;

    OpsecHomeSdState sd;
    bool bt_active;
    bool pin_set;
    bool stealth;

    OpsecHomeDrawLayout layout;
    bool locked; /**< idle / lock screen variant */

    /* D-pad dock: icons of the Left / Right shortcuts. NULL draws the
     * built-in glyph for the default action (Apps / Profile). */
    const Icon* dock_left;
    const Icon* dock_right;
} OpsecHomeModel;

void desktop_view_opsec_home_draw(Canvas* canvas, const OpsecHomeModel* model);
