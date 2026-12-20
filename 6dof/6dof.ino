#include <Servo.h>
#include <EEPROM.h>

/* ================= PINS ================= */
#define CH3_PIN 2   
#define CH4_PIN 3   
#define CH5_PIN 18  
#define CH6_PIN 19  

const int servoPins[6] = {4, 8, 9, 44, 45, 46};
Servo servo[6];

#define EEPROM_MAGIC 0xA5
#define EEPROM_ADDR  0

/* ================= VOLATILE PWM DATA ================= */
volatile uint32_t t[4]; 
volatile uint16_t rawPWM[4] = {1500, 1500, 1500, 1500};
volatile uint32_t lastSignalTime = 0;

/* ================= STATE VARS ================= */
uint16_t ch3Min = 2000, ch3Max = 1000, ch4Min = 2000, ch4Max = 1000;
float servoPos[6] = {1500, 1500, 1500, 1500, 1500, 1500};
bool calibrated = false;
uint32_t calibStartTime = 0;

void setup() {
  Serial.begin(115200);
  
  pinMode(CH3_PIN, INPUT); pinMode(CH4_PIN, INPUT);
  pinMode(CH5_PIN, INPUT); pinMode(CH6_PIN, INPUT);
  
  for (int i = 0; i < 6; i++) {
    servo[i].attach(servoPins[i], 900, 2100); 
    servo[i].writeMicroseconds(1500);
  }

  attachInterrupt(digitalPinToInterrupt(CH3_PIN), isr3, CHANGE);
  attachInterrupt(digitalPinToInterrupt(CH4_PIN), isr4, CHANGE);
  attachInterrupt(digitalPinToInterrupt(CH5_PIN), isr5, CHANGE);
  attachInterrupt(digitalPinToInterrupt(CH6_PIN), isr6, CHANGE);

  calibrated = loadCalibration();
  if (!calibrated) startCalibration();
  else Serial.println("✅ Ready: CH4 935-1970µs → Full 180° Mapping");
}

void loop() {
  uint16_t p[4];
  uint32_t lastSig;

  noInterrupts();
  for(int i = 0; i < 4; i++) p[i] = rawPWM[i];
  lastSig = lastSignalTime;
  interrupts();

  if (millis() - lastSig > 1000) return;

  // Manual Calibration Reset
  static uint32_t resetTimer = 0;
  if (p[0] > 1900 && p[2] < 1100 && p[3] > 1480 && p[3] < 1800) {
    if (resetTimer == 0) resetTimer = millis();
    if (millis() - resetTimer > 3000) {
      Serial.println("🔄 MANUAL RESET - Restarting calibration!");
      EEPROM.write(EEPROM_ADDR, 0x00);
      startCalibration();
      resetTimer = 0;
    }
  } else { 
    resetTimer = 0; 
  }

  // Calibration Logic
  if (!calibrated) {
    if (millis() - calibStartTime < 5000) {
      ch3Min = min(ch3Min, p[0]); ch3Max = max(ch3Max, p[0]);
      ch4Min = min(ch4Min, p[1]); ch4Max = max(ch4Max, p[1]);
      static bool flash = false;
      servo[0].writeMicroseconds(flash ? 1600 : 1400);
      flash = !flash;
      
      static uint32_t calibDebug = 0;
      if (millis() - calibDebug > 800) {
        Serial.print("🎯 CALIBRATING CH3["); Serial.print(ch3Min);
        Serial.print("-"); Serial.print(ch3Max); Serial.print("] CH4[");
        Serial.print(ch4Min); Serial.print("-"); Serial.println(ch4Max);
        calibDebug = millis();
      }
    } else {
      if(ch3Max - ch3Min > 200) {
        saveCalibration();
        calibrated = true;
        Serial.println("✅ Calibration Complete! CH4 935-1970µs → 180° Active");
        for (int i = 0; i < 6; i++) servo[i].writeMicroseconds(1500);
      } else { 
        startCalibration();
        Serial.println("❌ Insufficient stick travel - Restarting...");
      }
    }
    return;
  }

  // 🚀 PRECISE CH4 MAPPING: 935-1970µs → FULL 900-2100µs (0°-180°)
  if (p[2] > 1700) { 
    // CH3: Calibrated range → Full servo range
    int s3 = map(constrain(p[0], ch3Min, ch3Max), ch3Min, ch3Max, 900, 2100);
    
    // CH4: EXACT 935-1970µs → Full 900-2100µs servo range
    int s4;
    if (p[1] <= 935) s4 = 900;                          // Min: 0°
    else if (p[1] >= 1970) s4 = 2100;                    // Max: 180°  
    else s4 = map(p[1], 935, 1970, 900, 2100);          // Precise linear mapping
    
    int idx1, idx2;
    if (p[3] < 1250)      { idx1 = 0; idx2 = 1; }      // Mode 1: Pins 4,8
    else if (p[3] < 1750) { idx1 = 2; idx2 = 3; }      // Mode 2: Pins 9,44
    else                  { idx1 = 4; idx2 = 5; }      // Mode 3: Pins 45,46

    // 🎯 PERFECT MAPPING COMPLETE
    servoPos[idx1] = constrain(s3, 900, 2100);
    servoPos[idx2] = constrain(s4, 900, 2100);
  }

  // Update servos
  for (int i = 0; i < 6; i++) {
    servo[i].writeMicroseconds((int)servoPos[i]);
  }
  
  // Live telemetry with CH4 range display
  static uint32_t debugTime = 0;
  if (millis() - debugTime > 150) {
    Serial.print("CH3:"); Serial.print(p[0]);
    Serial.print(" CH4:"); Serial.print(p[1]);
    Serial.print(" CH5:"); Serial.print(p[2]);
    Serial.print(" CH6:"); Serial.print(p[3]);
    Serial.print(" | S0:"); Serial.print((int)servoPos[0]);
    Serial.print(" | CH4 Range:935-1970µs");
    Serial.println();
    debugTime = millis();
  }
  
  delayMicroseconds(50); 
}

/* ================= ISRs ================= */
void isr3() { if(digitalRead(CH3_PIN)) t[0]=micros(); else rawPWM[0]=(uint16_t)(micros()-t[0]); }
void isr4() { if(digitalRead(CH4_PIN)) t[1]=micros(); else rawPWM[1]=(uint16_t)(micros()-t[1]); }
void isr5() { if(digitalRead(CH5_PIN)) t[2]=micros(); else rawPWM[2]=(uint16_t)(micros()-t[2]); }
void isr6() { if(digitalRead(CH6_PIN)) t[3]=micros(); else {rawPWM[3]=(uint16_t)(micros()-t[3]); lastSignalTime=millis();} }

bool loadCalibration() {
  if (EEPROM.read(EEPROM_ADDR) != EEPROM_MAGIC) return false;
  EEPROM.get(EEPROM_ADDR + 1, ch3Min); EEPROM.get(EEPROM_ADDR + 3, ch3Max);
  EEPROM.get(EEPROM_ADDR + 5, ch4Min); EEPROM.get(EEPROM_ADDR + 7, ch4Max);
  return true;
}

void saveCalibration() {
  EEPROM.update(EEPROM_ADDR, EEPROM_MAGIC);
  EEPROM.put(EEPROM_ADDR + 1, ch3Min); EEPROM.put(EEPROM_ADDR + 3, ch3Max);
  EEPROM.put(EEPROM_ADDR + 5, ch4Min); EEPROM.put(EEPROM_ADDR + 7, ch4Max);
}

void startCalibration() {
  ch3Min = ch4Min = 2000; ch3Max = ch4Max = 1000;
  calibrated = false; calibStartTime = millis();
  Serial.println("🎯 CALIBRATION: Move CH3/CH4 full range (935-1970µs) for 5s!");
}
