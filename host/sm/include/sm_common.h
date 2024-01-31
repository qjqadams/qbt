#ifndef _SM_COMMON_H
#define _SM_COMMON_H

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

typedef enum sm_io_capability_e {
    SM_IO_CAPABILITY_DISPLAY_ONLY,
    SM_IO_CAPABILITY_DISPLAY_YES_NO,
    SM_IO_CAPABILITY_KEYBOARD_ONLY,
    SM_IO_CAPABILITY_NO_INPUT_NO_OUTPUT,
    SM_IO_CAPABILITY_KEYBOARD_DISPLAY,
} sm_io_capability_t;

typedef enum sm_key_generation_method_e {
    SM_KEY_GENERATION_METHOD_JUST_WORKS,
    SM_KEY_GENERATION_METHOD_PASSKEY_ENTRY,
    SM_KEY_GENERATION_METHOD_NUMERIC_COMPARISON,
    SM_KEY_GENERATION_METHOD_OUT_OF_BAND,
} sm_key_generation_method_t;

typedef struct sm_init_param_s {
    uint8_t IR[16];
    uint8_t ER[16];
    sm_io_capability_t IO_Capability;
    uint8_t AuthReq;
    uint8_t Maximum_Encryption_Key_Size;
    uint8_t Initiator_Key_Distribution;
    uint8_t Responder_Key_Distribution;
    uint8_t Local_Random_BD_ADDR[6];  // random device address
    uint8_t Own_Address_Type;
} sm_init_param_t;

#endif  // _SM_COMMON_H
