#include "../access_audit_i.h"

#include <lfrfid/lfrfid_dict_file.h>

#define NFC_FOLDER    EXT_PATH("nfc")
#define NFC_EXT       ".nfc"
#define LFRFID_FOLDER EXT_PATH("lfrfid")
#define LFRFID_EXT    ".rfid"

bool access_audit_save_report(AccessAudit* app, FuriString* out_path) {
    furi_check(app);
    AccessAuditResult* result = access_audit_worker_get_result(app->worker);
    if(!result->found) return false;

    storage_common_mkdir(app->storage, ACCESS_AUDIT_APP_FOLDER);

    FuriString* name = furi_string_alloc();
    access_audit_report_suggest_name(result, name);
    furi_string_printf(
        out_path,
        "%s/%s%s",
        ACCESS_AUDIT_APP_FOLDER,
        furi_string_get_cstr(name),
        ACCESS_AUDIT_REPORT_EXTENSION);
    furi_string_free(name);

    bool ok = false;
    File* file = storage_file_alloc(app->storage);
    if(storage_file_open(file, furi_string_get_cstr(out_path), FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        size_t len = furi_string_size(app->report);
        ok = storage_file_write(file, furi_string_get_cstr(app->report), len) == len;
    }
    storage_file_close(file);
    storage_file_free(file);
    return ok;
}

bool access_audit_save_credential(AccessAudit* app, FuriString* out_path) {
    furi_check(app);
    AccessAuditResult* result = access_audit_worker_get_result(app->worker);
    if(!result->found) return false;

    FuriString* name = furi_string_alloc();
    access_audit_report_suggest_name(result, name);

    bool ok = false;
    if(result->is_nfc) {
        storage_simply_mkdir(app->storage, NFC_FOLDER);
        furi_string_printf(out_path, "%s/%s%s", NFC_FOLDER, furi_string_get_cstr(name), NFC_EXT);
        ok = nfc_device_save(result->nfc_device, furi_string_get_cstr(out_path));
    } else {
        storage_simply_mkdir(app->storage, LFRFID_FOLDER);
        furi_string_printf(
            out_path, "%s/%s%s", LFRFID_FOLDER, furi_string_get_cstr(name), LFRFID_EXT);
        ok = lfrfid_dict_file_save(
            result->lf_dict, result->lf_protocol, furi_string_get_cstr(out_path));
    }
    furi_string_free(name);
    return ok;
}
