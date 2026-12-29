#ifndef HOPNOTE_VAULT_H
#define HOPNOTE_VAULT_H

#include "store.h"
#include <stdint.h>

#define HN_VAULT_MAGIC      "HNVLT001"
#define HN_VAULT_SALT_LEN   16
#define HN_VAULT_NONCE_LEN  12
#define HN_VAULT_TAG_LEN    16
#define HN_VAULT_KEY_LEN    32
#define HN_VAULT_ITERS      100000U

/* Returns 1 if <notes_dir>\_vault.hnv exists */
int  hn_vault_exists(const wchar_t *notes_dir);

/* Derive 32-byte AES-256 key from UTF-16 password via PBKDF2-HMAC-SHA256 */
int  hn_vault_derive_key(const wchar_t *password, const uint8_t salt[HN_VAULT_SALT_LEN],
                         uint32_t iterations, uint8_t out_key[HN_VAULT_KEY_LEN]);

/* Generate cryptographically secure random bytes */
int  hn_vault_random_bytes(uint8_t *buf, size_t len);

/* Create a new encrypted _vault.hnv in notes_dir and initialize st in vault mode */
int  hn_vault_create(CsStore *st, const wchar_t *notes_dir, const wchar_t *password);

/* Open & decrypt <notes_dir>\_vault.hnv into st (returns 1 on success, 0 on bad password/error) */
int  hn_vault_open(CsStore *st, const wchar_t *notes_dir, const wchar_t *password);

/* Re-encrypt and atomically write st->pages[] to <st->notes_dir>\_vault.hnv */
int  hn_vault_save(const CsStore *st);

/* Reload st->pages[] from <st->notes_dir>\_vault.hnv using st->vault_key */
int  hn_vault_reload(CsStore *st);

#endif /* HOPNOTE_VAULT_H */
