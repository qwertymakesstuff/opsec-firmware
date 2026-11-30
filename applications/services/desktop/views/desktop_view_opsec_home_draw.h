#pragma once

#include <gui/canvas.h>

typedef enum {
    OpsecHomeSdOk,
    OpsecHomeSdMissing,
    OpsecHomeSdError,
} OpsecHomeSdState;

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

    OpsecHomeSdState sd;
    bool bt_active;
    bool pin_set;
    bool stealth;
} OpsecHomeModel;

void desktop_view_opsec_home_draw(Canvas* canvas, const OpsecHomeModel* model);
