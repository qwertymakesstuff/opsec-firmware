#include "../access_audit_i.h"
#include <loader/loader.h>
#include <assets_icons.h>

static void access_audit_emulate_dialog_callback(DialogExResult result, void* context) {
    AccessAudit* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, result);
}

void access_audit_scene_emulate_on_enter(void* context) {
    AccessAudit* app = context;
    AccessAuditResult* result = access_audit_worker_get_result(app->worker);

    DialogEx* dialog = app->dialog;
    dialog_ex_reset(dialog);
    dialog_ex_set_header(dialog, "Emulate credential?", 64, 4, AlignCenter, AlignTop);

    const char* text = result->repro == ReproIdentifier ?
                           "Reproduces the identifier\nonly. Authorized use only." :
                           "Reproduces the captured\ncredential. Authorized use.";
    dialog_ex_set_text(dialog, text, 64, 26, AlignCenter, AlignTop);
    dialog_ex_set_left_button_text(dialog, "Cancel");
    dialog_ex_set_right_button_text(dialog, "Emulate");
    dialog_ex_set_context(dialog, app);
    dialog_ex_set_result_callback(dialog, access_audit_emulate_dialog_callback);

    view_dispatcher_switch_to_view(app->view_dispatcher, AccessAuditViewDialog);
}

bool access_audit_scene_emulate_on_event(void* context, SceneManagerEvent event) {
    AccessAudit* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == DialogExResultRight) {
            // Save to the standard folder, then hand off to the stock app,
            // which performs full, correct emulation.
            if(access_audit_save_credential(app, app->path)) {
                AccessAuditResult* result = access_audit_worker_get_result(app->worker);
                Loader* loader = furi_record_open(RECORD_LOADER);
                loader_start_with_gui_error(
                    loader,
                    result->is_nfc ? "NFC" : "125 kHz RFID",
                    furi_string_get_cstr(app->path));
                furi_record_close(RECORD_LOADER);
            } else {
                scene_manager_set_scene_state(app->scene_manager, AccessAuditSceneSaved, 0);
                scene_manager_next_scene(app->scene_manager, AccessAuditSceneSaved);
            }
            consumed = true;
        } else if(event.event == DialogExResultLeft) {
            scene_manager_previous_scene(app->scene_manager);
            consumed = true;
        }
    }
    return consumed;
}

void access_audit_scene_emulate_on_exit(void* context) {
    AccessAudit* app = context;
    dialog_ex_reset(app->dialog);
}
