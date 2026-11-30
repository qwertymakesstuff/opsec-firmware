#include "access_audit_result.h"

#include <nfc/protocols/iso14443_3a/iso14443_3a.h>

void access_audit_result_reset(AccessAuditResult* result) {
    furi_check(result);
    NfcDevice* device = result->nfc_device;
    memset(result, 0, sizeof(AccessAuditResult));
    result->nfc_device = device;
    result->auth = AuthClassUnknown;
    result->repro = ReproUnknown;
    result->nfc_base_protocol = NfcProtocolInvalid;
    result->nfc_top_protocol = NfcProtocolInvalid;
    result->lf_protocol = PROTOCOL_NO;
}

const char* access_audit_auth_class_name(AuthClass cls) {
    switch(cls) {
    case AuthClassIdentifier:
        return "Identifier";
    case AuthClassStatic:
        return "Static data";
    case AuthClassCrypto:
        return "Cryptographic";
    case AuthClassChallenge:
        return "Challenge-resp";
    default:
        return "Unknown";
    }
}

const char* access_audit_auth_class_detail(AuthClass cls) {
    switch(cls) {
    case AuthClassIdentifier:
        return "Access is granted on the identifier alone. The card performs "
               "no authentication; the control lives entirely in the reader.";
    case AuthClassStatic:
        return "The credential is static data read from memory and replayed. "
               "Any reader presenting the same bytes is accepted.";
    case AuthClassCrypto:
        return "The card authenticates with stored symmetric keys. Security "
               "depends on key secrecy and the strength of the cipher.";
    case AuthClassChallenge:
        return "The card and reader run a challenge-response exchange with "
               "session keys. The static data alone cannot be replayed.";
    default:
        return "The authentication model could not be established from a "
               "non-destructive read. Treat it as unverified.";
    }
}

const char* access_audit_repro_name(ReproClass repro) {
    switch(repro) {
    case ReproIdentifier:
        return "Identifier only";
    case ReproFull:
        return "Yes";
    case ReproInfeasible:
        return "No (non-destructive)";
    default:
        return "Unknown";
    }
}

const char* access_audit_repro_short(ReproClass repro) {
    switch(repro) {
    case ReproIdentifier:
        return "ID only";
    case ReproFull:
        return "Yes";
    case ReproInfeasible:
        return "No";
    default:
        return "?";
    }
}

void access_audit_format_uid(const AccessAuditResult* result, FuriString* out) {
    furi_check(result);
    furi_check(out);
    furi_string_reset(out);
    for(size_t i = 0; i < result->uid_len; i++) {
        furi_string_cat_printf(out, "%02X", result->uid[i]);
        if(i + 1 < result->uid_len) furi_string_push_back(out, ' ');
    }
    if(result->uid_len == 0) furi_string_set(out, "-");
}

/* --- NFC ---------------------------------------------------------------- */

typedef struct {
    NfcProtocol protocol;
    const char* technology;
    const char* name;
    AuthClass auth;
    ReproClass repro;
} NfcClassEntry;

/* Ordered most-specific first. The most specific detected protocol wins. */
static const NfcClassEntry nfc_class_table[] = {
    {NfcProtocolMfDesfire,
     "13.56 MHz (NFC-A)",
     "MIFARE DESFire",
     AuthClassChallenge,
     ReproInfeasible},
    {NfcProtocolMfPlus, "13.56 MHz (NFC-A)", "MIFARE Plus", AuthClassChallenge, ReproInfeasible},
    {NfcProtocolMfClassic, "13.56 MHz (NFC-A)", "MIFARE Classic", AuthClassCrypto, ReproInfeasible},
    {NfcProtocolMfUltralight,
     "13.56 MHz (NFC-A)",
     "MIFARE Ultralight / NTAG",
     AuthClassStatic,
     ReproIdentifier},
    {NfcProtocolNtag4xx, "13.56 MHz (NFC-A)", "NTAG 4xx (ISO-DEP)", AuthClassUnknown, ReproUnknown},
    {NfcProtocolType4Tag, "13.56 MHz (NFC-A)", "ISO-DEP Type 4", AuthClassUnknown, ReproUnknown},
    {NfcProtocolIso14443_4a,
     "13.56 MHz (NFC-A)",
     "ISO14443-4A smartcard",
     AuthClassUnknown,
     ReproUnknown},
    {NfcProtocolIso14443_4b,
     "13.56 MHz (NFC-B)",
     "ISO14443-4B smartcard",
     AuthClassUnknown,
     ReproUnknown},
    {NfcProtocolIso14443_3a,
     "13.56 MHz (NFC-A)",
     "ISO14443-3A token",
     AuthClassIdentifier,
     ReproIdentifier},
    {NfcProtocolIso14443_3b,
     "13.56 MHz (NFC-B)",
     "ISO14443-3B token",
     AuthClassUnknown,
     ReproUnknown},
    {NfcProtocolFelica, "13.56 MHz (FeliCa)", "FeliCa", AuthClassChallenge, ReproUnknown},
    {NfcProtocolSlix, "13.56 MHz (NFC-V)", "NXP ICODE SLIX", AuthClassStatic, ReproIdentifier},
    {NfcProtocolIso15693_3,
     "13.56 MHz (NFC-V)",
     "ISO15693 token",
     AuthClassIdentifier,
     ReproIdentifier},
    {NfcProtocolSt25tb, "13.56 MHz (NFC-B)", "ST25TB", AuthClassStatic, ReproIdentifier},
};

void access_audit_classify_nfc(
    AccessAuditResult* result,
    NfcDevice* device,
    NfcProtocol base_protocol,
    NfcProtocol top_protocol) {
    furi_check(result);
    furi_check(device);

    result->found = true;
    result->is_nfc = true;
    result->tech = AccessAuditTechHf;
    result->nfc_device = device;
    result->nfc_base_protocol = base_protocol;
    result->nfc_top_protocol = top_protocol;

    const NfcClassEntry* match = NULL;
    for(size_t i = 0; i < COUNT_OF(nfc_class_table); i++) {
        if(top_protocol == nfc_class_table[i].protocol ||
           nfc_protocol_has_parent(top_protocol, nfc_class_table[i].protocol)) {
            match = &nfc_class_table[i];
            break;
        }
    }

    if(match) {
        strncpy(result->technology, match->technology, sizeof(result->technology) - 1);
        strncpy(result->protocol, match->name, sizeof(result->protocol) - 1);
        result->auth = match->auth;
        result->repro = match->repro;
    } else {
        strncpy(result->technology, "13.56 MHz", sizeof(result->technology) - 1);
        const char* name = nfc_device_get_name(device, NfcDeviceNameTypeFull);
        strncpy(result->protocol, name ? name : "Unknown NFC", sizeof(result->protocol) - 1);
        result->auth = AuthClassUnknown;
        result->repro = ReproUnknown;
    }

    size_t uid_len = 0;
    const uint8_t* uid = nfc_device_get_uid(device, &uid_len);
    if(uid && uid_len <= ACCESS_AUDIT_UID_MAX) {
        memcpy(result->uid, uid, uid_len);
        result->uid_len = uid_len;
    }

    // Activation metadata where the base layer exposes it
    if(base_protocol == NfcProtocolIso14443_3a) {
        const Iso14443_3aData* data = nfc_device_get_data(device, NfcProtocolIso14443_3a);
        uint8_t atqa[2] = {0};
        iso14443_3a_get_atqa(data, atqa);
        snprintf(
            result->metadata,
            sizeof(result->metadata),
            "ATQA %02X%02X  SAK %02X  UID %u B",
            atqa[1],
            atqa[0],
            iso14443_3a_get_sak(data),
            (unsigned)uid_len);
    } else {
        snprintf(result->metadata, sizeof(result->metadata), "UID %u bytes", (unsigned)uid_len);
    }
}

/* --- LF ----------------------------------------------------------------- */

void access_audit_classify_lf(AccessAuditResult* result, ProtocolDict* dict, ProtocolId protocol) {
    furi_check(result);
    furi_check(dict);

    result->found = true;
    result->is_nfc = false;
    result->tech = AccessAuditTechLf;
    result->lf_dict = dict;
    result->lf_protocol = protocol;

    strncpy(result->technology, "125 kHz LF", sizeof(result->technology) - 1);

    const char* manufacturer = protocol_dict_get_manufacturer(dict, protocol);
    const char* name = protocol_dict_get_name(dict, protocol);
    if(manufacturer && name && strcmp(manufacturer, name) != 0 && manufacturer[0]) {
        snprintf(result->protocol, sizeof(result->protocol), "%s %s", manufacturer, name);
    } else {
        strncpy(result->protocol, name ? name : "Unknown LF", sizeof(result->protocol) - 1);
    }

    // 125 kHz transponders transmit a fixed identifier and perform no
    // on-card authentication. The access decision is entirely reader-side.
    result->auth = AuthClassIdentifier;
    result->repro = ReproFull;

    size_t size = protocol_dict_get_data_size(dict, protocol);
    if(size > ACCESS_AUDIT_UID_MAX) size = ACCESS_AUDIT_UID_MAX;
    protocol_dict_get_data(dict, protocol, result->uid, size);
    result->uid_len = size;

    FuriString* brief = furi_string_alloc();
    protocol_dict_render_brief_data(dict, brief, protocol);
    // Keep the first line only for the compact metadata field
    size_t newline = furi_string_search_char(brief, '\n', 0);
    if(newline != FURI_STRING_FAILURE) furi_string_left(brief, newline);
    strncpy(result->metadata, furi_string_get_cstr(brief), sizeof(result->metadata) - 1);
    furi_string_free(brief);
}
