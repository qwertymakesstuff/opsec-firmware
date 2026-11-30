#pragma once

#include <gui/view.h>

typedef struct AccessAuditScanView AccessAuditScanView;

typedef enum {
    AccessAuditScanPhaseHf,
    AccessAuditScanPhaseLf,
} AccessAuditScanPhase;

typedef struct {
    AccessAuditScanPhase phase;
    uint32_t tick;
} AccessAuditScanModel;

#include <gui/canvas.h>
/** Pure draw, shared by the view callback and host rendering */
void access_audit_scan_draw(Canvas* canvas, const AccessAuditScanModel* model);

AccessAuditScanView* access_audit_scan_view_alloc(void);
void access_audit_scan_view_free(AccessAuditScanView* view);
View* access_audit_scan_view_get_view(AccessAuditScanView* view);

void access_audit_scan_view_set_phase(AccessAuditScanView* view, AccessAuditScanPhase phase);
/** Advance the animation (call on a periodic tick) */
void access_audit_scan_view_tick(AccessAuditScanView* view);
