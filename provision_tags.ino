/*
  PRIORITY-X tag provisioning sketch
  ----------------------------------
  Writes a signed credential into block 4 of an RC522-compatible MIFARE Classic tag.

  Wiring: same RC522 wiring as the main project (SS=5, SCK=18, MOSI=23, MISO=19, RST=27, 3.3V).
  Needs px_crypto.h in the same folder (with the SAME PX_SECRET as priority_x.ino).

  Use: open Serial Monitor at 115200 baud, send a digit, then hold a tag on the reader.
    1 = Ambulance (P1)   2 = Fire & rescue (P2)   3 = Police (P3)   4 = Organ transport (P1)

  Only block 4 is written. The sector trailer (block 7) is never touched, so tags cannot be bricked.
  After re-provisioning a tag, send 'c' to the main firmware's serial console to clear stored counters.
*/
#include <SPI.h>
#include <MFRC522.h>
#include "px_crypto.h"

MFRC522 rfid(5, 27);   // SS, RST
const uint8_t PRIO_OF_TYPE[5] = {0, 1, 2, 3, 1};
const char* NAME_OF_TYPE[5]   = {"?", "AMBULANCE", "FIRE-RESCUE", "POLICE", "ORGAN-TRANSPORT"};
uint8_t pendingType = 0;

void setup() {
  Serial.begin(115200);
  SPI.begin(18, 19, 23, 5);
  rfid.PCD_Init();
  Serial.println("\nPRIORITY-X tag provisioning");
  Serial.println("Send 1=Ambulance 2=Fire 3=Police 4=Organ, then present the tag.");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c >= '1' && c <= '4') {
      pendingType = c - '0';
      Serial.printf("Type %d (%s, P%d) selected. Present the tag now...\n",
                    pendingType, NAME_OF_TYPE[pendingType], PRIO_OF_TYPE[pendingType]);
    }
  }
  if (!pendingType) return;
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  if (rfid.uid.size != 4) {
    Serial.println("Unsupported tag (UID is not 4 bytes). Use a MIFARE Classic 1K tag.");
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1(); pendingType = 0; return;
  }

  MFRC522::MIFARE_Key key;
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;       // factory default key A

  if (rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, 7, &key, &(rfid.uid)) != MFRC522::STATUS_OK) {
    Serial.println("Authentication failed (tag may not use the default key).");
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1(); pendingType = 0; return;
  }

  uint8_t blk[16];
  pxBuildBlock(rfid.uid.uidByte, pendingType, PRIO_OF_TYPE[pendingType], 1, blk);

  if (rfid.MIFARE_Write(4, blk, 16) != MFRC522::STATUS_OK) {
    Serial.println("Write failed.");
  } else {
    // read back and verify
    byte buf[18]; byte sz = sizeof(buf);
    uint8_t t, p; uint16_t ctr;
    if (rfid.MIFARE_Read(4, buf, &sz) == MFRC522::STATUS_OK &&
        pxBlockValid(rfid.uid.uidByte, buf, t, p, ctr)) {
      Serial.printf("OK: UID %02X%02X%02X%02X provisioned as %s (P%d), counter=%u\n",
                    rfid.uid.uidByte[0], rfid.uid.uidByte[1], rfid.uid.uidByte[2], rfid.uid.uidByte[3],
                    NAME_OF_TYPE[t], p, ctr);
    } else {
      Serial.println("Written, but read-back verification failed.");
    }
  }
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  pendingType = 0;
  Serial.println("Send another digit to provision the next tag.");
}
