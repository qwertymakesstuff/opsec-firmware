#include "../access_audit_i.h"
#include <opsec/opsec.h>

void access_audit_scene_scan_on_enter(void* context) {
    AccessAudit* app = context;
    access_audit_scan_view_set_phase(app->scan_view, AccessAuditScanPhaseHf);
    view_dispatcher_switch_to_view(app->view_dispatcher, AccessAuditViewScan);
    access_audit_worker_start_scan(app);
}

bool access_audit_scene_scan_on_event(void* context, SceneManagerEvent event) {
    AccessAudit* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeTick) {
        access_audit_scan_view_tick(app->scan_view);
        consumed = true;
    } else if(event.type == SceneManagerEventTypeCustom) {
        switch(event.event) {
        case AccessAuditCustomEventWorkerPhaseHf:
            access_audit_scan_view_set_phase(app->scan_view, AccessAuditScanPhaseHf);
            consumed = true;
            break;
        case AccessAuditCustomEventWorkerPhaseLf:
            access_audit_scan_view_set_phase(app->scan_view, AccessAuditScanPhaseLf);
            consumed = true;
            break;
        case AccessAuditCustomEventWorkerFound: {
            access_audit_worker_stop_scan(app);
            AccessAuditResult* result = access_audit_worker_get_result(app->worker);
            access_audit_report_build(result, app->report);

            Opsec* opsec = furi_record_open(RECORD_OPSEC);
            opsec_cue(opsec, OpsecCueConfirm);
            furi_record_close(RECORD_OPSEC);

            scene_manager_next_scene(app->scene_manager, AccessAuditSceneSummary);
            consumed = true;
            break;
        }
        default:
            break;
        }
    }
    return consumed;
}

void access_audit_scene_scan_on_exit(void* context) {
    AccessAudit* app = context;
    access_audit_worker_stop_scan(app);
}
