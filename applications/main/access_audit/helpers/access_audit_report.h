/**
 * @file access_audit_report.h
 * @brief Technical report generation for ACCESS AUDIT.
 */
#pragma once

#include "access_audit_result.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Build a full plain-text technical report for a captured credential. */
void access_audit_report_build(const AccessAuditResult* result, FuriString* out);

/** Suggest a base filename (no extension, no path) for saving. */
void access_audit_report_suggest_name(const AccessAuditResult* result, FuriString* out);

#ifdef __cplusplus
}
#endif
