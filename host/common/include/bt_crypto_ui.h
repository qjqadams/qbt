#ifndef _BT_CRYTO_UI_H
#define _BT_CRYTO_UI_H

void bt_crypto_aes_cmac(uint8_t *key_inv, uint8_t *plaintext_inv, uint16_t len, uint8_t *ciphertext_inv);
void bt_crypto_f4(const uint8_t *u_inv, const uint8_t *v_inv, const uint8_t *x_inv, uint8_t z, uint8_t *out_inv);
void bt_crypto_g2(uint8_t *u_inv, uint8_t *v_inv, uint8_t *x_inv, uint8_t *y_inv, uint8_t *out_inv);
void bt_crypto_f5(uint8_t *w_inv, uint8_t *n1_inv, uint8_t *n2_inv, uint8_t *a1_inv, uint8_t *a2_inv, uint8_t *out_inv);
void bt_crypto_f6(uint8_t *w_inv, uint8_t *n1_inv, uint8_t *n2_inv, uint8_t *r_inv, uint8_t *iocap_inv, uint8_t *a1_inv, uint8_t *a2_inv, uint8_t *out_inv);
void bt_crypto_e(uint8_t *key_inv, uint8_t *plaintext, uint8_t *ciphertext_inv);
void bt_crypto_d1(uint8_t *k_inv, uint8_t *d_inv, uint8_t *r_inv, uint8_t *out_inv);
void bt_crypto_c1(uint8_t *k_inv, uint8_t *r_inv, uint8_t *pres_inv, uint8_t *preq_inv, uint8_t *iat, uint8_t *ia_inv, uint8_t *rat, uint8_t *ra_inv, uint8_t *out_inv);
void bt_crypto_s1(uint8_t *k_inv, uint8_t *r1_inv, uint8_t *r2_inv, uint8_t *out_inv);
void bt_crypto_dm(uint8_t *k_inv, uint8_t *r_inv, uint8_t *out_inv);

#endif  // _BT_CRYTO_UI_H