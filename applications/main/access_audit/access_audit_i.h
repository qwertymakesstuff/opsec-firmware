#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/submenu.h>
#include <gui/modules/widget.h>
#include <gui/modules/popup.h>
#include <gui/modules/dialog_ex.h>
#include <notification/notification.h>
#include <storage/storage.h>
#include <dialogs/dialogs.h>

#include "helpers/access_audit_worker.h"
#include "helpers/access_audit_result.h"
#include "helpers/access_audit_report.h"
#include "views/access_audit_scan_view.h"
#include "views/access_audit_summary_view.h"
#include "scenes/access_audit_scene.h"

#define ACCESS_AUDIT_APP_FOLDER       EXT_PATH("apps_data/access_audit")
#define ACCESS_AUDIT_REPORT_EXTENSION ".txt"

typedef enum {
    AccessAuditViewScan,
    AccessAuditViewSummary,
    AccessAuditViewSubmenu,
    AccessAuditViewWidget,
    AccessAuditViewPopup,
    AccessAuditViewDialog,
} AccessAuditViewId;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    NotificationApp* notifications;
    Storage* storage;
    DialogsApp* dialogs;

    AccessAuditWorker* worker;

    AccessAuditScanView* scan_view;
    AccessAuditSummaryView* summary_view;
    Submenu* submenu;
    Widget* widget;
    Popup* popup;
    DialogEx* dialog;

    FuriString* report;
    FuriString* path;
} AccessAudit;

typedef enum {
    AccessAuditCustomEventWorkerFound = 100,
    AccessAuditCustomEventWorkerPhaseHf,
    AccessAuditCustomEventWorkerPhaseLf,
} AccessAuditCustomEvent;

void access_audit_worker_start_scan(AccessAudit* app);
void access_audit_worker_stop_scan(AccessAudit* app);

/** Save the captured credential as a standard .nfc / .rfid file for reuse by
 * the stock NFC / 125 kHz RFID apps. Returns true and sets out_path on
 * success. */
bool access_audit_save_credential(AccessAudit* app, FuriString* out_path);

/** Save the technical report as a .txt on the SD card. */
bool access_audit_save_report(AccessAudit* app, FuriString* out_path);
