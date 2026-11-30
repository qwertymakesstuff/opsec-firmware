#include "../access_audit_i.h"

static void access_audit_saved_popup_callback(void* context) {
    AccessAudit* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, 0);
}

void access_audit_scene_saved_on_enter(void* context) {
    AccessAudit* app = context;
    uint32_t state = scene_manager_get_scene_state(app->scene_manager, AccessAuditSceneSaved);

    popup_reset(app->popup);
    if(state == 0) {
        popup_set_header(app->popup, "Save failed", 64, 20, AlignCenter, AlignCenter);
        popup_set_text(app->popup, "Check the SD card", 64, 36, AlignCenter, AlignCenter);
    } else {
        popup_set_header(
            app->popup,
            state == 2 ? "Credential saved" : "Report saved",
            64,
            20,
            AlignCenter,
            AlignCenter);
        popup_set_text(
            app->popup, furi_string_get_cstr(app->path), 64, 36, AlignCenter, AlignCenter);
    }
    popup_set_timeout(app->popup, 1600);
    popup_set_context(app->popup, app);
    popup_set_callback(app->popup, access_audit_saved_popup_callback);
    popup_enable_timeout(app->popup);
    view_dispatcher_switch_to_view(app->view_dispatcher, AccessAuditViewPopup);
}

bool access_audit_scene_saved_on_event(void* context, SceneManagerEvent event) {
    AccessAudit* app = context;
    bool consumed = false;
    if(event.type == SceneManagerEventTypeCustom || event.type == SceneManagerEventTypeBack) {
        scene_manager_previous_scene(app->scene_manager);
        consumed = true;
    }
    return consumed;
}

void access_audit_scene_saved_on_exit(void* context) {
    AccessAudit* app = context;
    popup_reset(app->popup);
}
