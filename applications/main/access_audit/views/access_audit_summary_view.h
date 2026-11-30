#pragma once

#include <gui/view.h>
#include "../helpers/access_audit_result.h"

typedef struct AccessAuditSummaryView AccessAuditSummaryView;

typedef struct {
    char technology[32];
    char protocol[48];
    char uid[48];
    char metadata[128];
    AuthClass auth;
    ReproClass repro;
    bool is_nfc;
} AccessAuditSummaryModel;

#include <gui/canvas.h>
/** Pure draw, shared by the view callback and host rendering */
void access_audit_summary_draw(Canvas* canvas, const AccessAuditSummaryModel* model);

/** Populate a model from a result (also used by host rendering) */
void access_audit_summary_model_from_result(
    AccessAuditSummaryModel* model,
    const AccessAuditResult* result);

typedef void (*AccessAuditSummaryCallback)(void* context);

AccessAuditSummaryView* access_audit_summary_view_alloc(void);
void access_audit_summary_view_free(AccessAuditSummaryView* view);
View* access_audit_summary_view_get_view(AccessAuditSummaryView* view);

/** Copy displayable fields out of a captured result */
void access_audit_summary_view_set_result(
    AccessAuditSummaryView* view,
    const AccessAuditResult* result);

/** OK press callback (open actions) */
void access_audit_summary_view_set_callback(
    AccessAuditSummaryView* view,
    AccessAuditSummaryCallback callback,
    void* context);
