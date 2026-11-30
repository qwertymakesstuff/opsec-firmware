#include "access_audit_worker.h"

#include <nfc/nfc.h>
#include <nfc/nfc_scanner.h>
#include <nfc/nfc_poller.h>
#include <lfrfid/lfrfid_worker.h>
#include <lfrfid/protocols/lfrfid_protocols.h>

#define TAG "AccessAudit"

#define HF_PHASE_MS  2200
#define LF_PHASE_MS  2200
#define HF_POLL_MS   2500
#define MAX_DETECTED 8

typedef enum {
    WorkerFlagStop = (1 << 0),
    WorkerFlagHfDetected = (1 << 1),
    WorkerFlagHfReady = (1 << 2),
    WorkerFlagLfDone = (1 << 3),
} WorkerFlag;

#define WORKER_FLAG_ALL \
    (WorkerFlagStop | WorkerFlagHfDetected | WorkerFlagHfReady | WorkerFlagLfDone)

struct AccessAuditWorker {
    FuriThread* thread;
    FuriThreadId thread_id;
    volatile bool running;

    Nfc* nfc;
    ProtocolDict* lf_dict;
    LFRFIDWorker* lf_worker;

    // HF detection hand-off
    NfcProtocol detected[MAX_DETECTED];
    size_t detected_num;
    ProtocolId lf_protocol;

    AccessAuditResult result;

    AccessAuditWorkerCallback callback;
    void* context;
};

/* --- small helpers ------------------------------------------------------ */

static NfcProtocol access_audit_root_protocol(NfcProtocol protocol) {
    NfcProtocol root = protocol;
    NfcProtocol parent;
    while((parent = nfc_protocol_get_parent(root)) != NfcProtocolInvalid) {
        root = parent;
    }
    return root;
}

static size_t access_audit_protocol_depth(NfcProtocol protocol) {
    size_t depth = 0;
    while((protocol = nfc_protocol_get_parent(protocol)) != NfcProtocolInvalid) {
        depth++;
    }
    return depth;
}

/* Most specific = deepest in the protocol tree among those detected */
static NfcProtocol access_audit_pick_top(const NfcProtocol* list, size_t num) {
    NfcProtocol best = list[0];
    size_t best_depth = access_audit_protocol_depth(best);
    for(size_t i = 1; i < num; i++) {
        size_t depth = access_audit_protocol_depth(list[i]);
        if(depth > best_depth) {
            best = list[i];
            best_depth = depth;
        }
    }
    return best;
}

/* The poller event struct's first member is its type enum. Ready is enum
 * index 1 for every root protocol except ST25TB, where it is index 0. */
static bool access_audit_poller_is_ready(NfcProtocol root, const void* event_data) {
    const int type = *(const int*)event_data;
    const int ready = (root == NfcProtocolSt25tb) ? 0 : 1;
    return type == ready;
}

/* --- callbacks (run on library worker threads) -------------------------- */

static void access_audit_scanner_callback(NfcScannerEvent event, void* context) {
    AccessAuditWorker* worker = context;
    if(event.type == NfcScannerEventTypeDetected) {
        size_t num = event.data.protocol_num;
        if(num > MAX_DETECTED) num = MAX_DETECTED;
        memcpy(worker->detected, event.data.protocols, num * sizeof(NfcProtocol));
        worker->detected_num = num;
        furi_thread_flags_set(worker->thread_id, WorkerFlagHfDetected);
    }
}

static NfcCommand access_audit_poller_callback(NfcGenericEvent event, void* context) {
    AccessAuditWorker* worker = context;
    NfcProtocol root = access_audit_root_protocol(event.protocol);
    if(access_audit_poller_is_ready(root, event.event_data)) {
        furi_thread_flags_set(worker->thread_id, WorkerFlagHfReady);
        return NfcCommandStop;
    }
    return NfcCommandContinue;
}

static void
    access_audit_lf_callback(LFRFIDWorkerReadResult result, ProtocolId protocol, void* context) {
    AccessAuditWorker* worker = context;
    if(result == LFRFIDWorkerReadDone) {
        worker->lf_protocol = protocol;
        furi_thread_flags_set(worker->thread_id, WorkerFlagLfDone);
    }
}

static void access_audit_emit(AccessAuditWorker* worker, AccessAuditWorkerEvent event) {
    if(worker->callback) worker->callback(event, worker->context);
}

/* --- phases ------------------------------------------------------------- */

/* Returns true if a credential was captured. */
static bool access_audit_run_hf_phase(AccessAuditWorker* worker) {
    access_audit_emit(worker, AccessAuditWorkerEventPhaseHf);

    worker->detected_num = 0;
    NfcScanner* scanner = nfc_scanner_alloc(worker->nfc);
    nfc_scanner_start(scanner, access_audit_scanner_callback, worker);

    uint32_t flags = furi_thread_flags_wait(
        WorkerFlagHfDetected | WorkerFlagStop, FuriFlagWaitAny, HF_PHASE_MS);

    nfc_scanner_stop(scanner);
    nfc_scanner_free(scanner);

    if(flags & FuriFlagError) return false; // timeout: no card this phase
    if(flags & WorkerFlagStop) return false;
    if(!(flags & WorkerFlagHfDetected) || worker->detected_num == 0) return false;

    NfcProtocol top = access_audit_pick_top(worker->detected, worker->detected_num);
    NfcProtocol base = access_audit_root_protocol(top);

    NfcPoller* poller = nfc_poller_alloc(worker->nfc, base);
    nfc_poller_start(poller, access_audit_poller_callback, worker);

    flags =
        furi_thread_flags_wait(WorkerFlagHfReady | WorkerFlagStop, FuriFlagWaitAny, HF_POLL_MS);

    bool captured = false;
    if(!(flags & FuriFlagError) && (flags & WorkerFlagHfReady)) {
        const NfcDeviceData* data = nfc_poller_get_data(poller);
        if(data) {
            nfc_device_set_data(worker->result.nfc_device, base, data);
            access_audit_classify_nfc(&worker->result, worker->result.nfc_device, base, top);
            captured = true;
        }
    }

    nfc_poller_stop(poller);
    nfc_poller_free(poller);
    return captured;
}

static bool access_audit_run_lf_phase(AccessAuditWorker* worker) {
    access_audit_emit(worker, AccessAuditWorkerEventPhaseLf);

    worker->lf_protocol = PROTOCOL_NO;
    lfrfid_worker_read_start(
        worker->lf_worker, LFRFIDWorkerReadTypeAuto, access_audit_lf_callback, worker);

    uint32_t flags =
        furi_thread_flags_wait(WorkerFlagLfDone | WorkerFlagStop, FuriFlagWaitAny, LF_PHASE_MS);

    lfrfid_worker_stop(worker->lf_worker);

    if(flags & FuriFlagError) return false;
    if(flags & WorkerFlagStop) return false;
    if(!(flags & WorkerFlagLfDone) || worker->lf_protocol == PROTOCOL_NO) return false;

    access_audit_classify_lf(&worker->result, worker->lf_dict, worker->lf_protocol);
    return true;
}

static int32_t access_audit_worker_thread(void* context) {
    AccessAuditWorker* worker = context;
    // Set before any sub-worker starts so their callbacks can signal us
    worker->thread_id = furi_thread_get_current_id();

    lfrfid_worker_start_thread(worker->lf_worker);

    bool found = false;
    while(worker->running && !found) {
        if(furi_thread_flags_get() & WorkerFlagStop) break;
        if(access_audit_run_hf_phase(worker)) {
            found = true;
            break;
        }
        if(furi_thread_flags_get() & WorkerFlagStop) break;
        if(access_audit_run_lf_phase(worker)) {
            found = true;
            break;
        }
    }

    lfrfid_worker_stop_thread(worker->lf_worker);

    if(found) {
        access_audit_emit(worker, AccessAuditWorkerEventFound);
    }

    return 0;
}

/* --- public ------------------------------------------------------------- */

AccessAuditWorker* access_audit_worker_alloc(void) {
    AccessAuditWorker* worker = malloc(sizeof(AccessAuditWorker));
    memset(worker, 0, sizeof(AccessAuditWorker));

    worker->nfc = nfc_alloc();
    worker->lf_dict = protocol_dict_alloc(lfrfid_protocols, LFRFIDProtocolMax);
    worker->lf_worker = lfrfid_worker_alloc(worker->lf_dict);
    worker->result.nfc_device = nfc_device_alloc();
    access_audit_result_reset(&worker->result);

    worker->thread = furi_thread_alloc_ex(TAG, 4 * 1024, access_audit_worker_thread, worker);

    return worker;
}

void access_audit_worker_free(AccessAuditWorker* worker) {
    furi_check(worker);
    access_audit_worker_stop(worker);

    furi_thread_free(worker->thread);
    lfrfid_worker_free(worker->lf_worker);
    protocol_dict_free(worker->lf_dict);
    nfc_device_free(worker->result.nfc_device);
    nfc_free(worker->nfc);
    free(worker);
}

void access_audit_worker_start(
    AccessAuditWorker* worker,
    AccessAuditWorkerCallback callback,
    void* context) {
    furi_check(worker);
    furi_check(!worker->running);

    worker->callback = callback;
    worker->context = context;
    worker->running = true;

    access_audit_result_reset(&worker->result);

    furi_thread_start(worker->thread);
}

void access_audit_worker_stop(AccessAuditWorker* worker) {
    furi_check(worker);
    if(!worker->running) return;

    worker->running = false;
    furi_thread_flags_set(furi_thread_get_id(worker->thread), WorkerFlagStop);
    furi_thread_join(worker->thread);
}

AccessAuditResult* access_audit_worker_get_result(AccessAuditWorker* worker) {
    furi_check(worker);
    return &worker->result;
}
