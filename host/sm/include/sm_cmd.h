#ifndef _SM_CMD_H
#define _SM_CMD_H

#include <stdint.h>

// AuthReq
#define SM_AUTHREQ_FLAG_BONDING  (0x01 << 0)
#define SM_AUTHREQ_FLAG_MITM  (0x01 << 2)
#define SM_AUTHREQ_FLAG_SC  (0x01 << 3)
#define SM_AUTHREQ_FLAG_KEYPRESS  (0x01 << 4)
#define SM_AUTHREQ_FLAG_CT2  (0x01 << 5)
#define SM_AUTHREQ_FLAG_BONDING_MASK  (0x03 << 0)
#define SM_AUTHREQ_FLAG_MITM_MASK  (0x01 << 2)
#define SM_AUTHREQ_FLAG_SC_MASK  (0x01 << 3)
#define SM_AUTHREQ_FLAG_KEYPRESS_MASK  (0x01 << 4)
#define SM_AUTHREQ_FLAG_CT2_MASK  (0x01 << 5)

// Key_Distribution
#define SM_KEY_DISTRIBUTION_FLAG_ENCKEY  (0x01 << 0)
#define SM_KEY_DISTRIBUTION_FLAG_IDKEY  (0x01 << 1)
#define SM_KEY_DISTRIBUTION_FLAG_SIGNKEY  (0x01 << 2)
#define SM_KEY_DISTRIBUTION_FLAG_LINKKEY  (0x01 << 3)

// PAIRING METHODS
typedef enum sm_cmd_code_e {
    SM_PAIRING_REQUEST_CODE = 0x01,
    SM_PAIRING_RESPONSE_CODE = 0x02,
    SM_PAIRING_CONFIRM_CODE = 0x03,
    SM_PAIRING_RANDOM_CODE = 0x04,
    SM_PAIRING_FAILED_CODE = 0x05,
    SM_PAIRING_PUBLIC_KEY_CODE = 0x0C,
    SM_PAIRING_DHKEY_CHECK_CODE = 0x0D,
    SM_KEYPRESS_NOTIFICATION_CODE = 0x0E,
    // SECURITY IN BLUETOOTH LOW ENERGY
    SM_ENCRYPTION_INFORMATION_CODE = 0x06,
    SM_CENTRAL_IDENTIFICATION_CODE = 0x07,
    SM_IDENTITY_INFORMATION_CODE = 0x08,
    SM_IDENTITY_ADDRESS_INFORMATION_CODE = 0x09,
    SM_SIGNING_INFORMATION_CODE = 0x0A,
    SM_SECURITY_REQUEST_CODE = 0x0B,
} sm_cmd_code_t;

// SM_PAIRING_REQUEST_CODE  (0x01)
typedef enum sm_io_capability_e {
    SM_IO_CAPABILITY_DISPLAY_ONLY,
    SM_IO_CAPABILITY_DISPLAY_YES_NO,
    SM_IO_CAPABILITY_KEYBOARD_ONLY,
    SM_IO_CAPABILITY_NO_INPUT_NO_OUTPUT,
    SM_IO_CAPABILITY_KEYBOARD_DISPLAY,
} sm_io_capability_t;

typedef struct sm_pairing_request_parameter_s {
    uint8_t IO_Capability;  //sm_io_capability_t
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
    uint8_t Confirm_Value[16];
} __attribute__((packed)) sm_pairing_confirm_parameter_t;

// SM_PAIRING_RANDOM_CODE  (0x04)
typedef struct sm_pairing_random_parameter_s {
    uint8_t Random_value[16];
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
    uint8_t AddrType;
    uint8_t BD_ADDR[6];
} __attribute__((packed)) sm_identity_address_information_parameter_t;

// SM_SIGNING_INFORMATION_CODE  (0x0A)
typedef struct sm_signing_information_parameter_s {
    uint8_t Signature_Key[16];
} __attribute__((packed)) sm_signing_information_parameter_t;

// SM_SECURITY_REQUEST_CODE  (0x0B)
typedef struct sm_security_request_parameter_s {
    uint8_t AuthReq;
} __attribute__((packed)) sm_security_request_parameter_t;

typedef union sm_cmd_parameters_s {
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
} __attribute__((packed)) sm_cmd_parameters_t;

typedef struct sm_cmd_s {
    uint8_t Code;
    sm_cmd_parameters_t parameters;
} __attribute__((packed)) sm_cmd_t;

#endif  // _SM_CMD_H