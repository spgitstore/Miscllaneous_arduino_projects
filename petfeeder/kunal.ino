#include <Wire.h>
#include <RTClib.h>
#include <Servo.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>

// RTC and Servo objects
RTC_DS3231 rtc;
Servo feederServo;

// Feeding times (24-hour format)
const int maxFeedingTimes = 5;
int feedingHours[maxFeedingTimes];
int feedingMinutes[maxFeedingTimes];
int feedingCount = 0;

// Servo settings
const int servoPin = 9;
const int openPosition = 90;
const int closedPosition = 0;

// Keypad setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, 10};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// I2C LCD setup (Default address: 0x27)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// LCD update timing
unsigned long lastDisplayUpdate = 0;

// Function prototypes
int getNumberInput(String prompt, int length);
void updateLCD(DateTime now);
void feedPet();
void setDateTime();
void setFeedingTimes();

void setup() {
  Serial.begin(9600);
  Wire.begin();

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Pet Feeder Ready");

  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("Error: RTC not found!");
    lcd.clear();
    lcd.print("RTC not found!");
    while (1);
  }

  // Reset RTC time if it lost power
  if (rtc.lostPower()) {
    Serial.println("RTC lost power! Resetting...");
    lcd.clear();
    lcd.print("RTC Resetting...");
    delay(2000);
    rtc.adjust(DateTime(2023, 1, 1, 0, 0, 0)); // Default time
  }

  // Attach the servo
  feederServo.attach(servoPin);
  feederServo.write(closedPosition);

  Serial.println("🐶 Pet Feeder Initialized!");
  lcd.clear();
  lcd.print("Press A to Set Time");
}

void loop() {
  DateTime now = rtc.now();

  // Update LCD every second
  if (millis() - lastDisplayUpdate >= 1000) {
    updateLCD(now);
    lastDisplayUpdate = millis();
  }

  // Check feeding schedule
  for (int i = 0; i < feedingCount; i++) {
    if (now.hour() == feedingHours[i] && now.minute() == feedingMinutes[i] && now.second() == 0) {
      feedPet();
    }
  }

  // Check for user input
  char key = keypad.getKey();
  if (key == 'A') {
    setDateTime();
  } else if (key == 'B') {
    setFeedingTimes();
  }

  delay(50);
}

// Update the LCD with date and time
void updateLCD(DateTime now) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Date: ");
  lcd.print(now.year());
  lcd.print("/");
  lcd.print(now.month());
  lcd.print("/");
  lcd.print(now.day());

  lcd.setCursor(0, 1);
  lcd.print("Time: ");
  lcd.print(now.hour());
  lcd.print(":");
  lcd.print(now.minute());
  lcd.print(":");
  lcd.print(now.second());
}

// Function to feed the pet
void feedPet() {
  Serial.println("🍖 Feeding...");
  lcd.clear();
  lcd.print("Feeding...");

  feederServo.write(openPosition);
  delay(2000);
  feederServo.write(closedPosition);

  Serial.println("✅ Done!");
  lcd.clear();
  lcd.print("Feeding Done!");
  delay(2000);
}

// Function to set date and time via keypad
void setDateTime() {
  Serial.println("🔧 Set Date & Time...");
  lcd.clear();
  lcd.print("Set Date & Time");

  int year = getNumberInput("Year (YYYY):", 4);
  int month = getNumberInput("Month (MM):", 2);
  int day = getNumberInput("Day (DD):", 2);
  int hour = getNumberInput("Hour (24h):", 2);
  int minute = getNumberInput("Minutes:", 2);
  int second = 0; // Default to zero

  rtc.adjust(DateTime(year, month, day, hour, minute, second));
  Serial.println("✅ Time Set!");
  lcd.clear();
  lcd.print("Time Set!");
  delay(2000);
}

// Function to set feeding times
void setFeedingTimes() {
  Serial.println("🔧 Set Feeding Times...");
  lcd.clear();
  lcd.print("Set Feeding Times");

  feedingCount = 0;
  while (feedingCount < maxFeedingTimes) {
    lcd.clear();
    lcd.print("Feeding Time ");
    lcd.print(feedingCount + 1);

    int hour = getNumberInput("Hour (HH):", 2);
    int minute = getNumberInput("Minute (MM):", 2);

    feedingHours[feedingCount] = hour;
    feedingMinutes[feedingCount] = minute;
    feedingCount++;

    // Ask to add another feeding time
    if (feedingCount < maxFeedingTimes) {
      lcd.clear();
      lcd.print("Add another? Y/N");
      char key = keypad.waitForKey();
      if (key != 'C' && key != 'D') {
        break;
      }
    }
  }
}

// Function to get number input via keypad
int getNumberInput(String prompt, int length) {
  int number = 0;
  int count = 0;
  char key;

  Serial.println(prompt);
  lcd.clear();
  lcd.print(prompt);

  while (count < length) {
    key = keypad.getKey();
    if (key >= '0' && key <= '9') {
      number = number * 10 + (key - '0');
      count++;

      Serial.print(key);
      lcd.setCursor(count, 1);
      lcd.print(key);
      delay(1000);
    } else if (key == '#') {
      break;
    }
  }

  Serial.println();
  return number;
}
