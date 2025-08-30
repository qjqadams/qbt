#include <string.h>
#define DBG_LEVEL  (DBG_LEVEL_INFO)
#include "debug_log.h"
#include "cmac_mode.h"
#include "constants.h"

void bt_crypto_aes_cmac(uint8_t *key_inv, uint8_t *plaintext, uint16_t len, uint8_t *ciphertext_inv)
{
    struct tc_aes_key_sched_struct sched;
    struct tc_cmac_struct state;

    if (tc_cmac_setup(&state, key_inv, &sched) == TC_CRYPTO_FAIL)
    {
        DBG_EPRINTF("tc_cmac_setup error!!!\n");
        return;
    }

    if (tc_cmac_update(&state, plaintext, len) == TC_CRYPTO_FAIL)
    {
        DBG_EPRINTF("tc_cmac_update error!!!\n");
        return;
    }

    if (tc_cmac_final(ciphertext_inv, &state) == TC_CRYPTO_FAIL)
    {
        DBG_EPRINTF("tc_cmac_final error!!!\n");
        return;
    }

    return;
}

void bt_crypto_f4(uint8_t *u_inv, uint8_t *v_inv, uint8_t *x_inv, uint8_t z, uint8_t *out_inv)
{
	uint8_t tmp[65];

	memcpy(tmp, u_inv, 32);
	memcpy(tmp + 32, v_inv, 32);
	tmp[32+32] = z;
	bt_crypto_aes_cmac(x_inv, tmp, sizeof(tmp), out_inv);
}

void bt_crypto_g2(uint8_t *u_inv, uint8_t *v_inv, uint8_t *x_inv, uint8_t *y_inv, uint8_t *out_inv)
{
	uint8_t tmp[32 + 32 + 16] = {0};
    uint8_t ciphertext_inv[16] = {0};

	memcpy(tmp, u_inv, 32);
	memcpy(tmp + 32, v_inv, 32);
	memcpy(tmp + 32 + 32, y_inv, 16);
	bt_crypto_aes_cmac(x_inv, tmp, sizeof(tmp), ciphertext_inv);
    *(uint32_t *)out_inv = *(uint32_t *)&ciphertext_inv[12];
}

void bt_crypto_f5(uint8_t *w_inv, uint8_t *n1_inv, uint8_t *n2_inv, uint8_t *a1_inv, uint8_t *a2_inv, uint8_t *out_inv)
{
    uint8_t SALT_Inv[16] = {0x6C, 0x88, 0x83, 0x91, 0xAA, 0xF5, 0xA5, 0x38, 0x60, 0x37, 0x0B, 0xDB, 0x5A, 0x60, 0x83, 0xBE};
    uint8_t keyId_Inv[4] = {0x62, 0x74, 0x6c, 0x65};
    uint8_t T[16] = {0};
    uint8_t tmp[53] = {0};


    bt_crypto_aes_cmac(SALT_Inv, w_inv, 32, T);
    // AES-CMACT (Counter = 0 || keyID || N1 || N2 || A1 || A2 || Length = 256)
    tmp[0] = 0;
    memcpy(&tmp[1], keyId_Inv, 4);
    memcpy(&tmp[1 + 4], n1_inv, 16);
    memcpy(&tmp[1 + 4 + 16], n2_inv, 16);
    memcpy(&tmp[1 + 4 + 16 + 16], a1_inv, 7);
    memcpy(&tmp[1 + 4 + 16 + 16 + 7], a2_inv, 7);
    tmp[1 + 4 + 16 + 16 + 7 + 7] = 0x01;  //The high octave of Length
    tmp[1 + 4 + 16 + 16 + 7 + 7 + 1] = 0x00;  //The lower eight digits of Length
    bt_crypto_aes_cmac(T, tmp, 53, out_inv);
    // AES-CMACT (Counter = 1 || keyID || N1 || N2 || A1 || A2 || Length = 256)
    tmp[0] = 1;  //counter = 1
    bt_crypto_aes_cmac(T, tmp, 53, out_inv + 16);
}

void bt_crypto_f6(uint8_t *w_inv, uint8_t *n1_inv, uint8_t *n2_inv, uint8_t *r_inv, uint8_t *iocap_inv, uint8_t *a1_inv, uint8_t *a2_inv, uint8_t *out_inv)
{
    uint8_t tmp[65] = {0};

    memcpy(&tmp[0], n1_inv, 16);
    memcpy(&tmp[0 + 16], n2_inv, 16);
    memcpy(&tmp[0 + 16 + 16], r_inv, 16);
    memcpy(&tmp[0 + 16 + 16 + 16], iocap_inv, 3);
    memcpy(&tmp[0 + 16 + 16 + 16 + 3], a1_inv, 7);
    memcpy(&tmp[0 + 16 + 16 + 16 + 3 + 7], a2_inv, 7);
    bt_crypto_aes_cmac(w_inv, tmp, 65, out_inv);
}

void bt_crypto_e(uint8_t *key_inv, uint8_t *plaintext, uint8_t *ciphertext_inv)
{
	struct tc_aes_key_sched_struct s;

	if (tc_aes128_set_encrypt_key(&s, key_inv) == TC_CRYPTO_FAIL) {
        DBG_EPRINTF("tc_aes128_set_encrypt_key error!!!\n");
        return;
	}

	if (tc_aes_encrypt(ciphertext_inv, plaintext, &s) == TC_CRYPTO_FAIL) {
        DBG_EPRINTF("tc_aes_encrypt error!!!\n");
        return;
	}
}

void bt_crypto_d1(uint8_t *k_inv, uint8_t *d_inv, uint8_t *r_inv, uint8_t *out_inv)
{
    uint8_t tmp[16] = {0};

    // d’ = padding || r || d
    memcpy(tmp + 12, r_inv, 2);
    memcpy(tmp + 12 + 2, d_inv, 2);
    // e(k, d’)
    bt_crypto_e(k_inv, tmp, out_inv);
}

void bt_crypto_c1(uint8_t *k_inv, uint8_t *r_inv, uint8_t *pres_inv, uint8_t *preq_inv, uint8_t *iat, uint8_t *ia_inv, uint8_t *rat, uint8_t *ra_inv, uint8_t *out_inv)
{
    uint8_t p1[16] = {0};
    uint8_t p2[16] = {0};
    uint8_t i = 0;

    memcpy(p1, pres_inv, 7);
    memcpy(p1 + 7, preq_inv, 7);
    memcpy(p1 + 7 + 7, rat, 1);
    memcpy(p1 + 7 + 7 + 1, iat, 1);

    memcpy(p2 + 4, ia_inv, 6);
    memcpy(p2 + 4 + 6, ra_inv, 6);

    // r XOR p1
    for(i = 0; i < 16; i++) {
        p1[i] = p1[i] ^ r_inv[i];
    }
    // e(k, (r XOR p1))
    bt_crypto_e(k_inv, p1, out_inv);
    // e(k, (r XOR p1)) XOR p2
    for(i = 0; i < 16; i++) {
        p2[i] = p2[i] ^ out_inv[i];
    }
    // e(k, e(k, r XOR p1) XOR p2)
    bt_crypto_e(k_inv, p2, out_inv);
}

void bt_crypto_s1(uint8_t *k_inv, uint8_t *r1_inv, uint8_t *r2_inv, uint8_t *out_inv)
{
    uint8_t tmp[16] = {0};

    //r’ = r1’ || r2’
    memcpy(tmp, r1_inv + 8, 8);
    memcpy(tmp + 8, r2_inv + 8, 8);
    //e(k, r’)
    bt_crypto_e(k_inv, tmp, out_inv);
}

void bt_crypto_dm(uint8_t *k_inv, uint8_t *r_inv, uint8_t *out_inv)
{
    uint8_t tmp1[16] = {0};
    uint8_t tmp2[16] = {0};

    //r’ = padding || r
    memcpy(tmp1 + 8, r_inv, 8);
    //e(k, r’)
    bt_crypto_e(k_inv, tmp1, tmp2);
    //e(k, r’) mod 2^16
    memcpy(out_inv, &tmp2[14], 2);
}