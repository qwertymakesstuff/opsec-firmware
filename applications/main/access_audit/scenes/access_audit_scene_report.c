#include "../access_audit_i.h"

void access_audit_scene_report_on_enter(void* context) {
    AccessAudit* app = context;
    widget_reset(app->widget);
    widget_add_text_scroll_element(app->widget, 0, 0, 128, 64, furi_string_get_cstr(app->report));
    view_dispatcher_switch_to_view(app->view_dispatcher, AccessAuditViewWidget);
}

bool access_audit_scene_report_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void access_audit_scene_report_on_exit(void* context) {
    AccessAudit* app = context;
    widget_reset(app->widget);
}
