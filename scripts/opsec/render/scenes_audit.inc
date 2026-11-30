#include "../../../applications/main/access_audit/helpers/access_audit_result.c"
#include "../../../applications/main/access_audit/views/access_audit_scan_view.c"
#include "../../../applications/main/access_audit/views/access_audit_summary_view.c"

static void scene_audit_scan_hf(Canvas* c) {
    AccessAuditScanModel m = {.phase = AccessAuditScanPhaseHf, .tick = 7};
    access_audit_scan_draw(c, &m);
}
static void scene_audit_scan_lf(Canvas* c) {
    AccessAuditScanModel m = {.phase = AccessAuditScanPhaseLf, .tick = 13};
    access_audit_scan_draw(c, &m);
}
static void audit_summary(Canvas* c, const char* tech, const char* proto, const char* uid,
                          AuthClass auth, ReproClass repro, bool nfc) {
    AccessAuditSummaryModel m = {0};
    strncpy(m.technology, tech, sizeof(m.technology)-1);
    strncpy(m.protocol, proto, sizeof(m.protocol)-1);
    strncpy(m.uid, uid, sizeof(m.uid)-1);
    m.auth = auth; m.repro = repro; m.is_nfc = nfc;
    access_audit_summary_draw(c, &m);
}
static void scene_audit_classic(Canvas* c) {
    audit_summary(c, "13.56 MHz (NFC-A)", "MIFARE Classic", "04 A2 19 7C 55 21 90",
                  AuthClassCrypto, ReproInfeasible, true);
}
static void scene_audit_em(Canvas* c) {
    audit_summary(c, "125 kHz LF", "EM-Micro EM4100", "12 00 9A BC DE",
                  AuthClassIdentifier, ReproFull, false);
}
static void scene_audit_desfire(Canvas* c) {
    audit_summary(c, "13.56 MHz (NFC-A)", "MIFARE DESFire", "04 55 1A 2B 3C 4D 5E",
                  AuthClassChallenge, ReproInfeasible, true);
}
