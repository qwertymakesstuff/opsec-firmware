#include "../access_audit_i.h"

typedef enum {
    MenuItemFullReport,
    MenuItemSaveReport,
    MenuItemSaveCredential,
    MenuItemEmulate,
    MenuItemRescan,
} MenuItem;

static void access_audit_menu_callback(void* context, uint32_t index) {
    AccessAudit* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void access_audit_scene_menu_on_enter(void* context) {
    AccessAudit* app = context;
    AccessAuditResult* result = access_audit_worker_get_result(app->worker);
    Submenu* submenu = app->submenu;
    submenu_reset(submenu);
    submenu_set_header(submenu, "Access Audit");

    submenu_add_item(submenu, "Full report", MenuItemFullReport, access_audit_menu_callback, app);
    submenu_add_item(
        submenu, "Save report (.txt)", MenuItemSaveReport, access_audit_menu_callback, app);

    // Saving / emulating only when we hold reproducible data
    if(result->repro == ReproFull || result->repro == ReproIdentifier) {
        submenu_add_item(
            submenu, "Save credential", MenuItemSaveCredential, access_audit_menu_callback, app);
        submenu_add_item(submenu, "Emulate", MenuItemEmulate, access_audit_menu_callback, app);
    }
    submenu_add_item(submenu, "Rescan", MenuItemRescan, access_audit_menu_callback, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, AccessAuditViewSubmenu);
}

bool access_audit_scene_menu_on_event(void* context, SceneManagerEvent event) {
    AccessAudit* app = context;
    bool consumed = false;
    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        switch(event.event) {
        case MenuItemFullReport:
            scene_manager_next_scene(app->scene_manager, AccessAuditSceneReport);
            break;
        case MenuItemSaveReport:
            if(access_audit_save_report(app, app->path)) {
                scene_manager_set_scene_state(app->scene_manager, AccessAuditSceneSaved, 1);
            } else {
                scene_manager_set_scene_state(app->scene_manager, AccessAuditSceneSaved, 0);
            }
            scene_manager_next_scene(app->scene_manager, AccessAuditSceneSaved);
            break;
        case MenuItemSaveCredential:
            if(access_audit_save_credential(app, app->path)) {
                scene_manager_set_scene_state(app->scene_manager, AccessAuditSceneSaved, 2);
            } else {
                scene_manager_set_scene_state(app->scene_manager, AccessAuditSceneSaved, 0);
            }
            scene_manager_next_scene(app->scene_manager, AccessAuditSceneSaved);
            break;
        case MenuItemEmulate:
            scene_manager_next_scene(app->scene_manager, AccessAuditSceneEmulate);
            break;
        case MenuItemRescan:
            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, AccessAuditSceneScan);
            break;
        default:
            consumed = false;
            break;
        }
    }
    return consumed;
}

void access_audit_scene_menu_on_exit(void* context) {
    AccessAudit* app = context;
    submenu_reset(app->submenu);
}
