#include "access_audit_summary_view.h"

#include <opsec/opsec_ui.h>
#include <furi.h>
#include <input/input.h>
#include <gui/elements.h>

struct AccessAuditSummaryView {
    View* view;
    AccessAuditSummaryCallback callback;
    void* context;
};

static OpsecUiChipStyle access_audit_auth_chip_style(AuthClass auth) {
    switch(auth) {
    case AuthClassChallenge:
    case AuthClassCrypto:
        return OpsecUiChipSolid; // strong mechanism: highlight
    case AuthClassUnknown:
        return OpsecUiChipMuted;
    default:
        return OpsecUiChipOutline; // identifier / static: weak
    }
}

static void access_audit_summary_draw_cb(Canvas* canvas, void* _model) {
    access_audit_summary_draw(canvas, _model);
}

void access_audit_summary_draw(Canvas* canvas, const AccessAuditSummaryModel* model) {
    canvas_clear(canvas);

    opsec_ui_draw_header(canvas, "Access Audit", model->is_nfc ? "HF" : "LF");

    // Protocol (primary line)
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 22, model->protocol);

    // Technology + UID
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    canvas_draw_str(canvas, 2, 30, model->technology);
    canvas_set_font(canvas, FontSecondary);
    FuriString* uid_line = furi_string_alloc_printf("ID %s", model->uid);
    elements_string_fit_width(canvas, uid_line, 124);
    canvas_draw_str(canvas, 2, 40, furi_string_get_cstr(uid_line));
    furi_string_free(uid_line);

    // Auth chip + reproduction
    int32_t x = 2;
    x += opsec_ui_draw_chip(
             canvas,
             x,
             44,
             access_audit_auth_class_name(model->auth),
             access_audit_auth_chip_style(model->auth)) +
         3;
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    char repro[32];
    snprintf(repro, sizeof(repro), "CLONE: %s", access_audit_repro_short(model->repro));
    canvas_draw_str(canvas, x, 51, repro);

    // Hints
    int32_t hx = 2;
    hx += opsec_ui_draw_hint(canvas, hx, 62, OpsecUiGlyphOk, "Actions") + 6;
    opsec_ui_draw_hint(canvas, hx, 62, OpsecUiGlyphBack, "Rescan");
}

static bool access_audit_summary_input(InputEvent* event, void* context) {
    AccessAuditSummaryView* view = context;
    if(event->type == InputTypeShort && event->key == InputKeyOk) {
        if(view->callback) view->callback(view->context);
        return true;
    }
    return false;
}

AccessAuditSummaryView* access_audit_summary_view_alloc(void) {
    AccessAuditSummaryView* view = malloc(sizeof(AccessAuditSummaryView));
    view->callback = NULL;
    view->context = NULL;
    view->view = view_alloc();
    view_allocate_model(view->view, ViewModelTypeLocking, sizeof(AccessAuditSummaryModel));
    view_set_context(view->view, view);
    view_set_draw_callback(view->view, access_audit_summary_draw_cb);
    view_set_input_callback(view->view, access_audit_summary_input);
    return view;
}

void access_audit_summary_view_free(AccessAuditSummaryView* view) {
    furi_check(view);
    view_free(view->view);
    free(view);
}

View* access_audit_summary_view_get_view(AccessAuditSummaryView* view) {
    furi_check(view);
    return view->view;
}

void access_audit_summary_model_from_result(
    AccessAuditSummaryModel* model,
    const AccessAuditResult* result) {
    memset(model, 0, sizeof(AccessAuditSummaryModel));
    FuriString* uid = furi_string_alloc();
    access_audit_format_uid(result, uid);
    strncpy(model->technology, result->technology, sizeof(model->technology) - 1);
    strncpy(model->protocol, result->protocol, sizeof(model->protocol) - 1);
    strncpy(model->metadata, result->metadata, sizeof(model->metadata) - 1);
    strncpy(model->uid, furi_string_get_cstr(uid), sizeof(model->uid) - 1);
    model->auth = result->auth;
    model->repro = result->repro;
    model->is_nfc = result->is_nfc;
    furi_string_free(uid);
}

void access_audit_summary_view_set_result(
    AccessAuditSummaryView* view,
    const AccessAuditResult* result) {
    furi_check(view);
    furi_check(result);
    with_view_model(
        view->view,
        AccessAuditSummaryModel * model,
        { access_audit_summary_model_from_result(model, result); },
        true);
}

void access_audit_summary_view_set_callback(
    AccessAuditSummaryView* view,
    AccessAuditSummaryCallback callback,
    void* context) {
    furi_check(view);
    view->callback = callback;
    view->context = context;
}
