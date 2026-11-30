#include "../access_audit_i.h"

static void access_audit_summary_ok_callback(void* context) {
    AccessAudit* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, AccessAuditCustomEventWorkerFound);
}

void access_audit_scene_summary_on_enter(void* context) {
    AccessAudit* app = context;
    AccessAuditResult* result = access_audit_worker_get_result(app->worker);
    access_audit_summary_view_set_result(app->summary_view, result);
    access_audit_summary_view_set_callback(
        app->summary_view, access_audit_summary_ok_callback, app);
    view_dispatcher_switch_to_view(app->view_dispatcher, AccessAuditViewSummary);
}

bool access_audit_scene_summary_on_event(void* context, SceneManagerEvent event) {
    AccessAudit* app = context;
    bool consumed = false;
    if(event.type == SceneManagerEventTypeCustom) {
        // OK pressed on summary -> open actions menu
        scene_manager_next_scene(app->scene_manager, AccessAuditSceneMenu);
        consumed = true;
    }
    return consumed;
}

void access_audit_scene_summary_on_exit(void* context) {
    UNUSED(context);
}
