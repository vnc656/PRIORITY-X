// px_crypto.h - shared by priority_x.ino and provision_tags.ino
// Keyed credential for PRIORITY-X tags (HMAC-SHA256, truncated to 8 bytes).
//
// IMPORTANT: replace PX_SECRET with your own random 16 bytes, and keep the SAME
// value in both sketches. Anyone who knows this key can make valid tags.
//
// Tag data block (sector 1, block 4), 16 bytes:
//   [0]=vehicle type  [1]=priority  [2..3]=counter (big-endian)  [4..11]=MAC  [12..15]=0
//
// HONEST LIMIT: MIFARE Classic's own encryption (Crypto1) is broken. This scheme
// makes a casual UID clone useless and blocks replay of old dumps via the counter,
// but a real deployment needs DESFire EV2 / a secure element and managed keys.
#pragma once
#include <Arduino.h>
#include "mbedtls/md.h"

static const uint8_t PX_SECRET[16] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // PLACEHOLDER. Run tools/gen_secret.py and paste your own 16 bytes here.
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    // Use the SAME bytes in both sketches. Never commit your real key.
};

// MAC over: UID(4) | type | prio | counter(2)
static inline void pxMac(const uint8_t* uid, uint8_t type, uint8_t prio, uint16_t ctr, uint8_t* out8) {
  uint8_t msg[8];
  memcpy(msg, uid, 4);
  msg[4] = type;
  msg[5] = prio;
  msg[6] = (uint8_t)(ctr >> 8);
  msg[7] = (uint8_t)(ctr & 0xFF);
  uint8_t full[32];
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
                  PX_SECRET, sizeof(PX_SECRET), msg, sizeof(msg), full);
  memcpy(out8, full, 8);
}

static inline void pxBuildBlock(const uint8_t* uid, uint8_t type, uint8_t prio, uint16_t ctr, uint8_t* blk16) {
  memset(blk16, 0, 16);
  blk16[0] = type;
  blk16[1] = prio;
  blk16[2] = (uint8_t)(ctr >> 8);
  blk16[3] = (uint8_t)(ctr & 0xFF);
  pxMac(uid, type, prio, ctr, blk16 + 4);
}

// Returns true if the MAC in the block is valid for this UID. Fills type/prio/ctr.
static inline bool pxBlockValid(const uint8_t* uid, const uint8_t* blk, uint8_t& type, uint8_t& prio, uint16_t& ctr) {
  type = blk[0];
  prio = blk[1];
  ctr  = (uint16_t)((blk[2] << 8) | blk[3]);
  uint8_t mac[8];
  pxMac(uid, type, prio, ctr, mac);
  uint8_t diff = 0;                       // constant-time compare
  for (int i = 0; i < 8; i++) diff |= (uint8_t)(mac[i] ^ blk[4 + i]);
  return diff == 0;
}
