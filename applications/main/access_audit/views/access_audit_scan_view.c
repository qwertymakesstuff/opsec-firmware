#include "access_audit_scan_view.h"

#include <opsec/opsec_ui.h>
#include <furi.h>

#define SCAN_CENTER_X 32
#define SCAN_CENTER_Y 40

struct AccessAuditScanView {
    View* view;
};

static void access_audit_scan_draw_cb(Canvas* canvas, void* _model) {
    access_audit_scan_draw(canvas, _model);
}

void access_audit_scan_draw(Canvas* canvas, const AccessAuditScanModel* model) {
    canvas_clear(canvas);

    opsec_ui_draw_header(canvas, "Access Audit", "SCAN");

    // Expanding reticle: three rings sweeping outward
    const int32_t cx = SCAN_CENTER_X;
    const int32_t cy = SCAN_CENTER_Y;
    for(int32_t i = 0; i < 3; i++) {
        int32_t r = 3 + ((model->tick + i * 6) % 18);
        canvas_draw_circle(canvas, cx, cy, r);
    }
    // Static crosshair + core
    canvas_draw_line(canvas, cx - 2, cy, cx + 2, cy);
    canvas_draw_line(canvas, cx, cy - 2, cx, cy + 2);
    canvas_draw_disc(canvas, cx, cy, 1);

    // Phase panel on the right
    const bool hf = model->phase == AccessAuditScanPhaseHf;
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 62, 26, hf ? "13.56 MHz" : "125 kHz");
    opsec_ui_set_font(canvas, OpsecUiFontMicro);
    canvas_draw_str(canvas, 62, 35, hf ? "HF NFC / RFID" : "LF RFID");

    // Scanned/active markers
    opsec_ui_draw_chip(canvas, 62, 40, "HF", hf ? OpsecUiChipSolid : OpsecUiChipOutline);
    opsec_ui_draw_chip(canvas, 86, 40, "LF", hf ? OpsecUiChipOutline : OpsecUiChipSolid);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 62, "Hold card to Flipper back");
}

static void access_audit_scan_enter(void* context) {
    AccessAuditScanView* view = context;
    with_view_model(view->view, AccessAuditScanModel * model, { model->tick = 0; }, true);
}

AccessAuditScanView* access_audit_scan_view_alloc(void) {
    AccessAuditScanView* view = malloc(sizeof(AccessAuditScanView));
    view->view = view_alloc();
    view_allocate_model(view->view, ViewModelTypeLocking, sizeof(AccessAuditScanModel));
    view_set_context(view->view, view);
    view_set_draw_callback(view->view, access_audit_scan_draw_cb);
    view_set_enter_callback(view->view, access_audit_scan_enter);
    return view;
}

void access_audit_scan_view_free(AccessAuditScanView* view) {
    furi_check(view);
    view_free(view->view);
    free(view);
}

View* access_audit_scan_view_get_view(AccessAuditScanView* view) {
    furi_check(view);
    return view->view;
}

void access_audit_scan_view_set_phase(AccessAuditScanView* view, AccessAuditScanPhase phase) {
    furi_check(view);
    with_view_model(view->view, AccessAuditScanModel * model, { model->phase = phase; }, true);
}

void access_audit_scan_view_tick(AccessAuditScanView* view) {
    furi_check(view);
    with_view_model(view->view, AccessAuditScanModel * model, { model->tick++; }, true);
}
