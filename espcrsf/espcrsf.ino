#include <HardwareSerial.h>

#define RXD2 16
#define TXD2 17
#define CRSF_SYNC 0xC8
#define CRSF_MAX_PACKET_LEN 64
#define CRSF_TYPE_CHANNELS 0x16

uint16_t channels[16]; 
uint8_t serialBuffer[CRSF_MAX_PACKET_LEN];

void setup() {
  Serial.begin(115200);
  // RadioMaster/ELRS receivers use 420000 baud by default
  Serial2.begin(420000, SERIAL_8N1, RXD2, TXD2);
  Serial.println("10-Channel CRSF Decoder Started...");
}

void loop() {
  if (Serial2.available()) {
    uint8_t firstByte = Serial2.read();

    if (firstByte == CRSF_SYNC) {
      uint8_t len = Serial2.read();
      if (len > CRSF_MAX_PACKET_LEN || len < 2) return;

      // Read the rest of the frame (Type + Payload + CRC)
      Serial2.readBytes(serialBuffer, len);

      // 0x16 is the frame type for RC Channels
      if (serialBuffer[0] == CRSF_TYPE_CHANNELS) {
        decodeChannels(serialBuffer + 1);
        printTenChannels();
      }
    }
  }
}

// CRSF Unpacking Logic: 11 bits per channel
void decodeChannels(uint8_t* p) {
  channels[0]  = (p[0]    | p[1] << 8)                          & 0x07FF;
  channels[1]  = (p[1] >> 3 | p[2] << 5)                          & 0x07FF;
  channels[2]  = (p[2] >> 6 | p[3] << 2 | p[4] << 10)             & 0x07FF;
  channels[3]  = (p[4] >> 1 | p[5] << 7)                          & 0x07FF;
  channels[4]  = (p[5] >> 4 | p[6] << 4)                          & 0x07FF;
  channels[5]  = (p[6] >> 7 | p[7] << 1 | p[8] << 9)              & 0x07FF;
  channels[6]  = (p[8] >> 2 | p[9] << 6)                          & 0x07FF;
  channels[7]  = (p[9] >> 5 | p[10] << 3)                         & 0x07FF;
  
  // Channels 9-16 (Next 11 bytes)
  channels[8]  = (p[11]   | p[12] << 8)                         & 0x07FF;
  channels[9]  = (p[12] >> 3 | p[13] << 5)                        & 0x07FF;
  channels[10] = (p[13] >> 6 | p[14] << 2 | p[15] << 10)           & 0x07FF;
  channels[11] = (p[15] >> 1 | p[16] << 7)                        & 0x07FF;
  channels[12] = (p[16] >> 4 | p[17] << 4)                        & 0x07FF;
  channels[13] = (p[17] >> 7 | p[18] << 1 | p[19] << 9)           & 0x07FF;
  channels[14] = (p[19] >> 2 | p[20] << 6)                        & 0x07FF;
  channels[15] = (p[20] >> 5 | p[21] << 3)                        & 0x07FF;
}

void printTenChannels() {
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 200) { // Slower print for readability
    lastPrint = millis();
    Serial.print("CH1-5: ");
    for(int i=0; i<5; i++) { Serial.print(channels[i]); Serial.print(" "); }
    Serial.print("| CH6-10: ");
    for(int i=5; i<10; i++) { Serial.print(channels[i]); Serial.print(" "); }
    Serial.println();
  }
}