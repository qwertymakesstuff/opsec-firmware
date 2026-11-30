#include "access_audit_i.h"

static void access_audit_worker_callback(AccessAuditWorkerEvent event, void* context) {
    AccessAudit* app = context;
    switch(event) {
    case AccessAuditWorkerEventFound:
        view_dispatcher_send_custom_event(app->view_dispatcher, AccessAuditCustomEventWorkerFound);
        break;
    case AccessAuditWorkerEventPhaseHf:
        view_dispatcher_send_custom_event(
            app->view_dispatcher, AccessAuditCustomEventWorkerPhaseHf);
        break;
    case AccessAuditWorkerEventPhaseLf:
        view_dispatcher_send_custom_event(
            app->view_dispatcher, AccessAuditCustomEventWorkerPhaseLf);
        break;
    }
}

void access_audit_worker_start_scan(AccessAudit* app) {
    access_audit_worker_start(app->worker, access_audit_worker_callback, app);
}

void access_audit_worker_stop_scan(AccessAudit* app) {
    access_audit_worker_stop(app->worker);
}

static bool access_audit_custom_event_callback(void* context, uint32_t event) {
    AccessAudit* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool access_audit_back_event_callback(void* context) {
    AccessAudit* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static void access_audit_tick_event_callback(void* context) {
    AccessAudit* app = context;
    scene_manager_handle_tick_event(app->scene_manager);
}

static AccessAudit* access_audit_alloc(void) {
    AccessAudit* app = malloc(sizeof(AccessAudit));
    memset(app, 0, sizeof(AccessAudit));

    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->storage = furi_record_open(RECORD_STORAGE);
    app->dialogs = furi_record_open(RECORD_DIALOGS);

    app->report = furi_string_alloc();
    app->path = furi_string_alloc();

    app->worker = access_audit_worker_alloc();

    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&access_audit_scene_handlers, app);

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(
        app->view_dispatcher, access_audit_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, access_audit_back_event_callback);
    view_dispatcher_set_tick_event_callback(
        app->view_dispatcher, access_audit_tick_event_callback, 100);

    app->scan_view = access_audit_scan_view_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher,
        AccessAuditViewScan,
        access_audit_scan_view_get_view(app->scan_view));

    app->summary_view = access_audit_summary_view_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher,
        AccessAuditViewSummary,
        access_audit_summary_view_get_view(app->summary_view));

    app->submenu = submenu_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, AccessAuditViewSubmenu, submenu_get_view(app->submenu));

    app->widget = widget_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, AccessAuditViewWidget, widget_get_view(app->widget));

    app->popup = popup_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, AccessAuditViewPopup, popup_get_view(app->popup));

    app->dialog = dialog_ex_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, AccessAuditViewDialog, dialog_ex_get_view(app->dialog));

    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    return app;
}

static void access_audit_free(AccessAudit* app) {
    furi_check(app);

    access_audit_worker_stop(app->worker);

    view_dispatcher_remove_view(app->view_dispatcher, AccessAuditViewScan);
    view_dispatcher_remove_view(app->view_dispatcher, AccessAuditViewSummary);
    view_dispatcher_remove_view(app->view_dispatcher, AccessAuditViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, AccessAuditViewWidget);
    view_dispatcher_remove_view(app->view_dispatcher, AccessAuditViewPopup);
    view_dispatcher_remove_view(app->view_dispatcher, AccessAuditViewDialog);

    access_audit_scan_view_free(app->scan_view);
    access_audit_summary_view_free(app->summary_view);
    submenu_free(app->submenu);
    widget_free(app->widget);
    popup_free(app->popup);
    dialog_ex_free(app->dialog);

    view_dispatcher_free(app->view_dispatcher);
    scene_manager_free(app->scene_manager);

    access_audit_worker_free(app->worker);

    furi_string_free(app->report);
    furi_string_free(app->path);

    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);

    free(app);
}

int32_t access_audit_app(void* p) {
    UNUSED(p);
    AccessAudit* app = access_audit_alloc();

    scene_manager_next_scene(app->scene_manager, AccessAuditSceneScan);
    view_dispatcher_run(app->view_dispatcher);

    access_audit_free(app);
    return 0;
}
