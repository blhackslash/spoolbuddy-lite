// Reads the data of a Bambu Lab spool tag (MIFARE Classic 1K).
#pragma once

#include <Arduino.h>
#include <PN532.h>

struct BambuTag {
  // The blocks Bambuddy decodes: variant, type, name, colour/weight,
  // temperatures, and the ID that both tags of a spool share.
  static constexpr uint8_t BLOCKS[] = {1, 2, 4, 5, 6, 9};
  static constexpr uint8_t BLOCK_COUNT = sizeof(BLOCKS);

  uint8_t data[BLOCK_COUNT][16];

  // Reads all blocks of the tag that was just selected.
  bool read(PN532& nfc, uint8_t* uid, uint8_t uidLength);

  // Block 9 as hex, or "" if the tag holds none.
  String trayUuid() const;
};

String toHex(const uint8_t* bytes, size_t length);
