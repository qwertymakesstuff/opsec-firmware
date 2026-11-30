#include <furi.h>
#include <gui/elements.h>
#include <assets_icons.h>

#include "../desktop_i.h"
#include "desktop_view_lock_menu.h"

extern const uint8_t u8g2_font_4x6_tr[];

typedef enum {
    DesktopLockMenuIndexLock,
    DesktopLockMenuIndexStealth,
    DesktopLockMenuIndexDummy,

    DesktopLockMenuIndexTotalCount
} DesktopLockMenuIndex;

void desktop_lock_menu_set_callback(
    DesktopLockMenuView* lock_menu,
    DesktopLockMenuViewCallback callback,
    void* context) {
    furi_assert(lock_menu);
    furi_assert(callback);
    lock_menu->callback = callback;
    lock_menu->context = context;
}

void desktop_lock_menu_set_dummy_mode_state(DesktopLockMenuView* lock_menu, bool dummy_mode) {
    with_view_model(
        lock_menu->view,
        DesktopLockMenuViewModel * model,
        { model->dummy_mode = dummy_mode; },
        true);
}

void desktop_lock_menu_set_stealth_mode_state(DesktopLockMenuView* lock_menu, bool stealth_mode) {
    with_view_model(
        lock_menu->view,
        DesktopLockMenuViewModel * model,
        { model->stealth_mode = stealth_mode; },
        true);
}

void desktop_lock_menu_set_idx(DesktopLockMenuView* lock_menu, uint8_t idx) {
    furi_assert(idx < DesktopLockMenuIndexTotalCount);
    with_view_model(
        lock_menu->view, DesktopLockMenuViewModel * model, { model->idx = idx; }, true);
}

/* OPSEC lock menu: plain list under the status bar, inverted selection */
#define LOCK_MENU_ROW_HEIGHT 16
#define LOCK_MENU_X          6
#define LOCK_MENU_WIDTH      116

void desktop_lock_menu_draw_callback(Canvas* canvas, void* model) {
    DesktopLockMenuViewModel* m = model;

    canvas_set_color(canvas, ColorBlack);
    // Dotted rule under the status bar, as on the home screen
    for(int32_t x = 0; x < 128; x += 2) {
        canvas_draw_dot(canvas, x, 11);
    }

    for(size_t i = 0; i < DesktopLockMenuIndexTotalCount; ++i) {
        const char* str = NULL;
        const char* hint = NULL;

        if(i == DesktopLockMenuIndexLock) {
            str = "Lock";
        } else if(i == DesktopLockMenuIndexStealth) {
            str = m->stealth_mode ? "Unmute" : "Mute";
            hint = m->stealth_mode ? "MUTED" : NULL;
        } else if(i == DesktopLockMenuIndexDummy) { //-V547
            str = m->dummy_mode ? "Default Mode" : "Dummy Mode";
            hint = m->dummy_mode ? "DUMMY" : NULL;
        }

        const int32_t y = STATUS_BAR_Y_SHIFT + 1 + i * LOCK_MENU_ROW_HEIGHT;
        if(m->idx == i) {
            canvas_draw_rbox(canvas, LOCK_MENU_X, y, LOCK_MENU_WIDTH, LOCK_MENU_ROW_HEIGHT - 1, 2);
            canvas_set_color(canvas, ColorWhite);
        }

        if(str) { //-V547
            canvas_set_font(canvas, m->idx == i ? FontPrimary : FontSecondary);
            canvas_draw_str(canvas, LOCK_MENU_X + 6, y + 11, str);
        }
        if(hint) {
            canvas_set_custom_u8g2_font(canvas, u8g2_font_4x6_tr);
            canvas_draw_str_aligned(
                canvas, LOCK_MENU_X + LOCK_MENU_WIDTH - 5, y + 10, AlignRight, AlignBottom, hint);
        }
        canvas_set_color(canvas, ColorBlack);
    }
}

View* desktop_lock_menu_get_view(DesktopLockMenuView* lock_menu) {
    furi_assert(lock_menu);
    return lock_menu->view;
}

bool desktop_lock_menu_input_callback(InputEvent* event, void* context) {
    furi_assert(event);
    furi_assert(context);

    DesktopLockMenuView* lock_menu = context;
    uint8_t idx = 0;
    bool consumed = false;
    bool dummy_mode = false;
    bool stealth_mode = false;
    bool update = false;

    with_view_model(
        lock_menu->view,
        DesktopLockMenuViewModel * model,
        {
            if((event->type == InputTypeShort) || (event->type == InputTypeRepeat)) {
                if(event->key == InputKeyUp) {
                    if(model->idx == 0) {
                        model->idx = DesktopLockMenuIndexTotalCount - 1;
                    } else {
                        model->idx = CLAMP(model->idx - 1, DesktopLockMenuIndexTotalCount - 1, 0);
                    }
                    update = true;
                    consumed = true;
                } else if(event->key == InputKeyDown) {
                    if(model->idx == DesktopLockMenuIndexTotalCount - 1) {
                        model->idx = 0;
                    } else {
                        model->idx = CLAMP(model->idx + 1, DesktopLockMenuIndexTotalCount - 1, 0);
                    }
                    update = true;
                    consumed = true;
                }
            }
            idx = model->idx;
            dummy_mode = model->dummy_mode;
            stealth_mode = model->stealth_mode;
        },
        update);

    if(event->key == InputKeyOk) {
        if(idx == DesktopLockMenuIndexLock) {
            if(event->type == InputTypeShort) {
                lock_menu->callback(DesktopLockMenuEventLock, lock_menu->context);
            }
        } else if(idx == DesktopLockMenuIndexStealth) {
            if((stealth_mode == false) && (event->type == InputTypeShort)) {
                lock_menu->callback(DesktopLockMenuEventStealthModeOn, lock_menu->context);
            } else if((stealth_mode == true) && (event->type == InputTypeShort)) {
                lock_menu->callback(DesktopLockMenuEventStealthModeOff, lock_menu->context);
            }
        } else if(idx == DesktopLockMenuIndexDummy) {
            if((dummy_mode == false) && (event->type == InputTypeShort)) {
                lock_menu->callback(DesktopLockMenuEventDummyModeOn, lock_menu->context);
            } else if((dummy_mode == true) && (event->type == InputTypeShort)) {
                lock_menu->callback(DesktopLockMenuEventDummyModeOff, lock_menu->context);
            }
        }
        consumed = true;
    }

    return consumed;
}

DesktopLockMenuView* desktop_lock_menu_alloc(void) {
    DesktopLockMenuView* lock_menu = malloc(sizeof(DesktopLockMenuView));
    lock_menu->view = view_alloc();
    view_allocate_model(lock_menu->view, ViewModelTypeLocking, sizeof(DesktopLockMenuViewModel));
    view_set_context(lock_menu->view, lock_menu);
    view_set_draw_callback(lock_menu->view, (ViewDrawCallback)desktop_lock_menu_draw_callback);
    view_set_input_callback(lock_menu->view, desktop_lock_menu_input_callback);

    return lock_menu;
}

void desktop_lock_menu_free(DesktopLockMenuView* lock_menu_view) {
    furi_assert(lock_menu_view);

    view_free(lock_menu_view->view);
    free(lock_menu_view);
}
