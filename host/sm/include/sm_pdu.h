#ifndef _SM_PDU_H
#define _SM_PDU_H

#include <stdint.h>

// PAIRING METHODS
#define SM_PAIRING_REQUEST_CODE  (0x01)
#define SM_PAIRING_RESPONSE_CODE  (0x02)
#define SM_PAIRING_CONFIRM_CODE  (0x03)
#define SM_PAIRING_RANDOM_CODE  (0x04)
#define SM_PAIRING_FAILED_CODE  (0x05)
#define SM_PAIRING_PUBLIC_KEY_CODE  (0x0C)
#define SM_PAIRING_DHKEY_CHECK_CODE  (0x0D)
#define SM_KEYPRESS_NOTIFICATION_CODE  (0x0E)
// SECURITY IN BLUETOOTH LOW ENERGY
#define SM_ENCRYPTION_INFORMATION_CODE  (0x06)
#define SM_CENTRAL_IDENTIFICATION_CODE  (0x07)
#define SM_IDENTITY_INFORMATION_CODE  (0x08)
#define SM_IDENTITY_ADDRESS_INFORMATION_CODE  (0x09)
#define SM_SIGNING_INFORMATION_CODE  (0x0A)
#define SM_SECURITY_REQUEST_CODE  (0x0B)

// SM_PAIRING_REQUEST_CODE  (0x01)
typedef struct sm_pairing_request_parameter_s {
    uint8_t IO_Capability;
    uint8_t OOB_data_flag;
    uint8_t AuthReq;
    uint8_t Maximum_Encryption_Key_Size;
    uint8_t Initiator_Key_Distribution;
    uint8_t Responder_Key_Distribution;
} __attribute__((packed)) sm_pairing_request_parameter_t;

// SM_PAIRING_RESPONSE_CODE  (0x02)
typedef struct sm_pairing_response_parameter_s {
    uint8_t IO_Capability;
    uint8_t OOB_data_flag;
    uint8_t AuthReq;
    uint8_t Maximum_Encryption_Key_Size;
    uint8_t Initiator_Key_Distribution;
    uint8_t Responder_Key_Distribution;
} __attribute__((packed)) sm_pairing_response_parameter_t;

// SM_PAIRING_CONFIRM_CODE  (0x03)
typedef struct sm_pairing_confirm_parameter_s {
    uint16_t Confirm_Value;
} __attribute__((packed)) sm_pairing_confirm_parameter_t;

// SM_PAIRING_RANDOM_CODE  (0x04)
typedef struct sm_pairing_random_parameter_s {
    uint16_t Random_value;
} __attribute__((packed)) sm_pairing_random_parameter_t;

// SM_PAIRING_FAILED_CODE  (0x05)
typedef struct sm_pairing_failed_parameter_s {
    uint8_t Reason;
} __attribute__((packed)) sm_pairing_failed_parameter_t;

// SM_PAIRING_PUBLIC_KEY_CODE  (0x0C)
typedef struct sm_pairing_public_key_parameter_s {
    uint8_t Public_Key_X[32];
    uint8_t Public_Key_Y[32];
} __attribute__((packed))sm_pairing_public_key_parameter_t;

// SM_PAIRING_DHKEY_CHECK_CODE  (0x0D)
typedef struct sm_pairing_dhkey_check_parameter_s {
    uint8_t DHKey_Check[16];
} __attribute__((packed)) sm_pairing_dhkey_check_parameter_t;

// SM_KEYPRESS_NOTIFICATION_CODE  (0x0E)
typedef struct sm_keypress_notification_parameter_s {
    uint8_t Notification_Type;
} __attribute__((packed)) sm_keypress_notification_parameter_t;

// SM_ENCRYPTION_INFORMATION_CODE  (0x06)
typedef struct sm_encryption_information_parameter_s {
    uint8_t Long_Term_Key[16];
} __attribute__((packed)) sm_encryption_information_parameter_t;

// SM_CENTRAL_IDENTIFICATION_CODE  (0x07)
typedef struct sm_central_identification_parameter_s {
    uint8_t EDIV[2];
    uint8_t Rand[8];
} __attribute__((packed)) sm_central_identification_parameter_t;

// SM_IDENTITY_INFORMATION_CODE  (0x08)
typedef struct sm_identity_information_parameter_s {
    uint8_t Identity_Resolving_Key[16];
} __attribute__((packed)) sm_identity_information_parameter_t;

// SM_IDENTITY_ADDRESS_INFORMATION_CODE  (0x09)
typedef struct sm_identity_address_information_parameter_s {
    uint8_t Code;
    uint8_t AddrType;
    uint8_t BD_ADDR[6];
} __attribute__((packed)) sm_identity_address_information_parameter_t;

// SM_SIGNING_INFORMATION_CODE  (0x0A)
typedef struct sm_signing_information_parameter_s {
    uint8_t Code;
    uint8_t Signature_Key;
} __attribute__((packed)) sm_signing_information_parameter_t;

// SM_SECURITY_REQUEST_CODE  (0x0B)
typedef struct sm_security_request_parameter_s {
    uint8_t Code;
    uint8_t AuthReq;
} __attribute__((packed)) sm_security_request_parameter_t;

typedef struct sm_pdu_parameters_s {
    sm_pairing_request_parameter_t pairing_request;
    sm_pairing_response_parameter_t pairing_response;
    sm_pairing_confirm_parameter_t pairing_confirm;
    sm_pairing_random_parameter_t pairing_random;
    sm_pairing_failed_parameter_t pairing_failed;
    sm_pairing_public_key_parameter_t pairing_public_key;
    sm_pairing_dhkey_check_parameter_t pairing_dhkey_check;
    sm_keypress_notification_parameter_t keypress_notification;
    sm_encryption_information_parameter_t encryption_information;
    sm_central_identification_parameter_t central_identification;
    sm_identity_information_parameter_t identity_information;
    sm_identity_address_information_parameter_t identity_address_information;
    sm_signing_information_parameter_t signing_information;
    sm_security_request_parameter_t security_request;
} __attribute__((packed)) sm_pdu_parameters_t;

typedef struct sm_pdu_s {
    uint8_t Code;
    sm_pdu_parameters_t parameters;
} __attribute__((packed)) sm_pdu_t;

#endif  // _SM_PDU_H