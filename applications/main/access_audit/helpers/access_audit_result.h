/**
 * @file access_audit_result.h
 * @brief Result model and classification for ACCESS AUDIT.
 *
 * Holds a single captured credential and the technical assessment derived
 * from it. Classification is deliberately conservative: when the mechanism
 * cannot be established from an authorized, non-destructive read, it is
 * reported as unknown rather than guessed.
 */
#pragma once

#include <furi.h>
#include <nfc/nfc_device.h>
#include <lfrfid/protocols/lfrfid_protocols.h>
#include <toolbox/protocols/protocol_dict.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Radio technology the credential was found on */
typedef enum {
    AccessAuditTechNone,
    AccessAuditTechLf, /**< 125 kHz low frequency */
    AccessAuditTechHf, /**< 13.56 MHz high frequency */
} AccessAuditTech;

/** Access-control authentication model */
typedef enum {
    AuthClassUnknown, /**< Could not be established */
    AuthClassIdentifier, /**< Access granted on identifier (UID/ID) alone */
    AuthClassStatic, /**< Static stored credential data, read then replayed */
    AuthClassCrypto, /**< Cryptographic auth with stored symmetric keys */
    AuthClassChallenge, /**< Challenge-response (session, mutual auth) */
    AuthClassCount,
} AuthClass;

/** How confidently the credential can be reproduced for demonstration */
typedef enum {
    ReproUnknown, /**< Cannot state without more information */
    ReproIdentifier, /**< Identifier can be emulated; reader policy decides */
    ReproFull, /**< Full credential captured and reproducible */
    ReproInfeasible, /**< Not reproducible by non-destructive means */
} ReproClass;

#define ACCESS_AUDIT_UID_MAX 16

typedef struct {
    bool found;
    AccessAuditTech tech;

    char technology[32]; /**< e.g. "125 kHz LF", "13.56 MHz (NFC-A)" */
    char protocol[48]; /**< Protocol / card family name */

    uint8_t uid[ACCESS_AUDIT_UID_MAX];
    size_t uid_len;

    char metadata[128]; /**< ATQA/SAK, LF data brief, etc. */

    AuthClass auth;
    ReproClass repro;

    /* Capture handles for save / emulation. Exactly one branch is valid. */
    bool is_nfc;
    NfcDevice* nfc_device; /**< Owned; base-protocol data for UID emulation */
    NfcProtocol nfc_base_protocol; /**< Protocol actually captured */
    NfcProtocol nfc_top_protocol; /**< Most specific detected protocol (for naming) */

    ProtocolDict* lf_dict; /**< Not owned; borrowed from worker */
    ProtocolId lf_protocol; /**< Decoded LF protocol id */
} AccessAuditResult;

/** Reset a result to empty (does not free nfc_device) */
void access_audit_result_reset(AccessAuditResult* result);

/** Human label for an authentication class */
const char* access_audit_auth_class_name(AuthClass cls);

/** One-line explanation of an authentication class */
const char* access_audit_auth_class_detail(AuthClass cls);

/** Human label for a reproducibility class */
const char* access_audit_repro_name(ReproClass repro);

/** Compact label for a reproducibility class (summary chip line) */
const char* access_audit_repro_short(ReproClass repro);

/** Fill technology, protocol, auth and reproducibility from a captured NFC
 * device. top_protocol is the most specific detected protocol. */
void access_audit_classify_nfc(
    AccessAuditResult* result,
    NfcDevice* device,
    NfcProtocol base_protocol,
    NfcProtocol top_protocol);

/** Fill fields from a captured LF RFID protocol in the given dictionary. */
void access_audit_classify_lf(AccessAuditResult* result, ProtocolDict* dict, ProtocolId protocol);

/** Format the UID as space-separated hex into out */
void access_audit_format_uid(const AccessAuditResult* result, FuriString* out);

#ifdef __cplusplus
}
#endif
