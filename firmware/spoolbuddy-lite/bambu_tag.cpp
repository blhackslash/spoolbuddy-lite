#include "bambu_tag.h"

#if __has_include("mbedtls/hkdf.h")
#include "mbedtls/hkdf.h"
#else  // arduino-esp32 4 (mbedTLS 4) only has the PSA API
#include "psa/crypto.h"
#endif

constexpr uint8_t BambuTag::BLOCKS[];

static const uint8_t SALT[16] = {0x9a, 0x75, 0x9c, 0xf2, 0xc4, 0xf7, 0xca, 0xff,
                                 0x22, 0x2c, 0xb9, 0x76, 0x9b, 0x41, 0xbc, 0x96};
static const uint8_t INFO[7] = {'R', 'F', 'I', 'D', '-', 'A', '\0'};

// HKDF-SHA256 of the UID: key A of each of the 16 sectors, 6 bytes each.
static bool deriveKeys(const uint8_t* uid, uint8_t uidLength, uint8_t keys[96]) {
#if __has_include("mbedtls/hkdf.h")
  const mbedtls_md_info_t* sha256 = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  return sha256 && mbedtls_hkdf(sha256, SALT, sizeof(SALT), uid, uidLength, INFO, sizeof(INFO), keys, 96) == 0;
#else
  psa_key_derivation_operation_t op = PSA_KEY_DERIVATION_OPERATION_INIT;
  bool ok = psa_crypto_init() == PSA_SUCCESS &&
            psa_key_derivation_setup(&op, PSA_ALG_HKDF(PSA_ALG_SHA_256)) == PSA_SUCCESS &&
            psa_key_derivation_input_bytes(&op, PSA_KEY_DERIVATION_INPUT_SALT, SALT, sizeof(SALT)) == PSA_SUCCESS &&
            psa_key_derivation_input_bytes(&op, PSA_KEY_DERIVATION_INPUT_SECRET, uid, uidLength) == PSA_SUCCESS &&
            psa_key_derivation_input_bytes(&op, PSA_KEY_DERIVATION_INPUT_INFO, INFO, sizeof(INFO)) == PSA_SUCCESS &&
            psa_key_derivation_output_bytes(&op, keys, 96) == PSA_SUCCESS;
  psa_key_derivation_abort(&op);
  return ok;
#endif
}

bool BambuTag::read(PN532& nfc, uint8_t* uid, uint8_t uidLength) {
  uint8_t keys[96];
  if (!deriveKeys(uid, uidLength, keys)) return false;

  int sector = -1;
  for (uint8_t i = 0; i < BLOCK_COUNT; i++) {
    uint8_t block = BLOCKS[i];
    if (block / 4 != sector) {
      sector = block / 4;
      if (!nfc.mifareclassic_AuthenticateBlock(uid, uidLength, block, 0, &keys[sector * 6])) return false;
    }
    if (!nfc.mifareclassic_ReadDataBlock(block, data[i])) return false;
  }
  return true;
}

String BambuTag::trayUuid() const {
  const uint8_t* id = data[BLOCK_COUNT - 1];
  for (uint8_t i = 0; i < 16; i++) {
    if (id[i]) return toHex(id, 16);
  }
  return "";
}

String toHex(const uint8_t* bytes, size_t length) {
  static const char DIGITS[] = "0123456789ABCDEF";
  String hex;
  hex.reserve(length * 2);
  for (size_t i = 0; i < length; i++) {
    hex += DIGITS[bytes[i] >> 4];
    hex += DIGITS[bytes[i] & 0x0F];
  }
  return hex;
}
