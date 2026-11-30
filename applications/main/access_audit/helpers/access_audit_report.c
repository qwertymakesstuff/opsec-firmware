#include "access_audit_report.h"
#include "access_audit_version.h"

#include <furi_hal_rtc.h>
#include <furi_hal_version.h>

static void access_audit_report_recommendations(const AccessAuditResult* result, FuriString* out) {
    furi_string_cat_str(out, "RECOMMENDATIONS\n");
    switch(result->auth) {
    case AuthClassIdentifier:
        furi_string_cat_str(
            out,
            "- The identifier is public and trivially cloned. Do not rely on\n"
            "  it as a sole access factor.\n"
            "- Migrate to a credential with cryptographic challenge-response\n"
            "  (e.g. DESFire EV2/EV3 with diversified AES keys).\n"
            "- Add a second factor (PIN, mobile) for sensitive areas.\n");
        break;
    case AuthClassStatic:
        furi_string_cat_str(
            out,
            "- Static memory can be read and replayed. Any secret stored on\n"
            "  the card should be considered disclosed.\n"
            "- Move secrets server-side; use the card only as an identifier\n"
            "  bound to a cryptographic credential.\n"
            "- Where passwords are supported, ensure they are enabled and\n"
            "  unique per deployment.\n");
        break;
    case AuthClassCrypto:
        furi_string_cat_str(
            out,
            "- Symmetric-key cards are only as strong as key management and\n"
            "  the cipher. Legacy ciphers (e.g. Crypto1) are broken.\n"
            "- Replace with AES-based credentials and per-card key\n"
            "  diversification; never ship default or shared keys.\n"
            "- Audit readers for key storage and rotation.\n");
        break;
    case AuthClassChallenge:
        furi_string_cat_str(
            out,
            "- Challenge-response resists replay. Keep firmware and key\n"
            "  diversification current, and disable legacy fallback modes.\n"
            "- Verify readers enforce mutual authentication, not UID checks.\n");
        break;
    default:
        furi_string_cat_str(
            out,
            "- The mechanism is unverified. Confirm with the vendor and with\n"
            "  authorized reader-side testing before trusting it.\n"
            "- Assume identifier-only until proven otherwise.\n");
        break;
    }
}

void access_audit_report_build(const AccessAuditResult* result, FuriString* out) {
    furi_check(result);
    furi_check(out);
    furi_string_reset(out);

    DateTime dt;
    furi_hal_rtc_get_datetime(&dt);
    const char* name = furi_hal_version_get_name_ptr();

    furi_string_cat_printf(out, "OPSEC ACCESS AUDIT %s\n", ACCESS_AUDIT_VERSION);
    furi_string_cat_printf(
        out,
        "%04u-%02u-%02u %02u:%02u  device %s\n",
        dt.year,
        dt.month,
        dt.day,
        dt.hour,
        dt.minute,
        name ? name : "Flipper");
    furi_string_cat_str(out, "========================\n\n");

    if(!result->found) {
        furi_string_cat_str(out, "No credential captured.\n");
        return;
    }

    FuriString* uid = furi_string_alloc();
    access_audit_format_uid(result, uid);

    furi_string_cat_str(out, "SCAN RESULT\n");
    furi_string_cat_printf(
        out,
        "Field        %s\n",
        result->tech == AccessAuditTechLf ? "125 kHz LF" : "13.56 MHz HF");
    furi_string_cat_printf(out, "Technology   %s\n", result->technology);
    furi_string_cat_printf(out, "Protocol     %s\n", result->protocol);
    furi_string_cat_printf(out, "Identifier   %s\n", furi_string_get_cstr(uid));
    furi_string_cat_printf(out, "Metadata     %s\n\n", result->metadata);

    furi_string_cat_str(out, "AUTHENTICATION\n");
    furi_string_cat_printf(out, "Model        %s\n", access_audit_auth_class_name(result->auth));
    furi_string_cat_printf(out, "%s\n\n", access_audit_auth_class_detail(result->auth));

    furi_string_cat_str(out, "REPRODUCTION\n");
    furi_string_cat_printf(out, "Demonstrable %s\n", access_audit_repro_name(result->repro));
    switch(result->repro) {
    case ReproFull:
        furi_string_cat_str(
            out,
            "The decoded credential was captured in full and can be emulated\n"
            "for an authorized demonstration.\n\n");
        break;
    case ReproIdentifier:
        furi_string_cat_str(
            out,
            "Only the identifier was captured. Emulation reproduces the UID;\n"
            "whether that opens the door depends on reader policy. A readable\n"
            "UID is not proof of a working clone.\n\n");
        break;
    case ReproInfeasible:
        furi_string_cat_str(
            out,
            "The credential authenticates cryptographically. It cannot be\n"
            "reproduced by a non-destructive read of the card.\n\n");
        break;
    default:
        furi_string_cat_str(
            out, "Reproducibility is unknown until the mechanism is confirmed.\n\n");
        break;
    }

    furi_string_cat_str(out, "LIMITATIONS\n");
    furi_string_cat_str(
        out,
        "- Assessment is based on a passive, non-destructive read only.\n"
        "- No keys were recovered and no brute-force was attempted.\n"
        "- Reader and back-end policy were not evaluated.\n\n");

    access_audit_report_recommendations(result, out);

    furi_string_cat_str(
        out,
        "\nAuthorized security assessment use only. Test credentials you own\n"
        "or are explicitly permitted to assess.\n");

    furi_string_free(uid);
}

void access_audit_report_suggest_name(const AccessAuditResult* result, FuriString* out) {
    furi_check(result);
    furi_check(out);
    FuriString* uid = furi_string_alloc();
    access_audit_format_uid(result, uid);
    // Strip spaces for a compact filename
    furi_string_replace_all(uid, " ", "");
    furi_string_printf(
        out,
        "Audit_%s_%s",
        result->tech == AccessAuditTechLf ? "LF" : "HF",
        furi_string_get_cstr(uid));
    furi_string_free(uid);
}
