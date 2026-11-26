/*
 * DitNode OLED Display Test
 * Development milestone: v0.5.0-alpha
 * Copyright: Robby Wideman (KJ6GCS)
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define I2C_SDA 21
#define I2C_SCL 22

#define DIT_PIN 13
#define DAH_PIN 14

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1
);

bool dacDetected = false;
bool lastDit = false;
bool lastDah = false;

bool detectDevice(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void updateDisplay(bool dit, bool dah) {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Yellow header
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.println("DitNode");

  // Blue information area
  display.setTextSize(1);
  display.setCursor(0, 19);
  display.println("v0.5.0-alpha");
  display.println("KJ6GCS");
  display.println("OLED: OK");

  display.print("DAC: ");
  display.println(dacDetected ? "DETECTED" : "MISSING");

  display.setCursor(0, 54);
  display.print("DIT:");
  display.print(dit ? "ON " : "OFF");

  display.print(" DAH:");
  display.print(dah ? "ON" : "OFF");

  display.display();
}

void setup() {

  Serial.begin(115200);
  delay(1000);

  pinMode(DIT_PIN, INPUT_PULLUP);
  pinMode(DAH_PIN, INPUT_PULLUP);

  // Initialize DAC reset pin
  pinMode(4, OUTPUT);
  digitalWrite(4, LOW);
  delay(100);
  digitalWrite(4, HIGH);
  delay(100);

Wire.begin(I2C_SDA, I2C_SCL);

  Serial.println("DitNode OLED Test");
  Serial.println("Scanning I2C bus...");

  for (uint8_t address = 1; address < 127; address++) {

    if (detectDevice(address)) {
      Serial.printf(
        "[I2C] Device found: 0x%02X\n",
        address
      );
    }
  }

  dacDetected = detectDevice(0x18);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS,
        false,
        false)) {

    Serial.println("[ERROR] OLED initialization failed");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("[OLED] Initialized");

  updateDisplay(false, false);
}

void loop() {

  bool dit = digitalRead(DIT_PIN) == LOW;
  bool dah = digitalRead(DAH_PIN) == LOW;

  if (dit != lastDit || dah != lastDah) {

    updateDisplay(dit, dah);

    lastDit = dit;
    lastDah = dah;
  }

  delay(10);
}