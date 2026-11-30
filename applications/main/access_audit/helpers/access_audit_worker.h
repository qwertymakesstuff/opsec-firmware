/**
 * @file access_audit_worker.h
 * @brief Combined LF + HF scanning engine for ACCESS AUDIT.
 *
 * The radio can only drive one field at a time, so the worker alternates
 * between a 13.56 MHz NFC phase and a 125 kHz LF phase on a dedicated
 * thread until a credential is captured or scanning is stopped. All reads
 * are the standard, non-destructive activation/decode reads provided by the
 * firmware's own drivers; no key-recovery or brute-force is performed.
 */
#pragma once

#include "access_audit_result.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AccessAuditWorker AccessAuditWorker;

typedef enum {
    AccessAuditWorkerEventPhaseHf, /**< Entered the 13.56 MHz phase */
    AccessAuditWorkerEventPhaseLf, /**< Entered the 125 kHz phase */
    AccessAuditWorkerEventFound, /**< A credential was captured (result ready) */
} AccessAuditWorkerEvent;

typedef void (*AccessAuditWorkerCallback)(AccessAuditWorkerEvent event, void* context);

AccessAuditWorker* access_audit_worker_alloc(void);
void access_audit_worker_free(AccessAuditWorker* worker);

/** Begin alternating scan. The callback is invoked from the worker thread. */
void access_audit_worker_start(
    AccessAuditWorker* worker,
    AccessAuditWorkerCallback callback,
    void* context);

/** Stop scanning and join the worker thread. Safe to call when stopped. */
void access_audit_worker_stop(AccessAuditWorker* worker);

/** Access the captured result (valid after an AccessAuditWorkerEventFound). */
AccessAuditResult* access_audit_worker_get_result(AccessAuditWorker* worker);

#ifdef __cplusplus
}
#endif
