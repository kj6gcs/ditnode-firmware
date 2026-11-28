/*
 * DitNode CTRL1 Button Diagnostic
 * Hardware Rev 0.1 + CTRL1
 *
 * Copyright (c) 2026 Robby Wideman (KJ6GCS)
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <Arduino.h>

const uint8_t buttonPins[] = {34, 35, 36, 39};

const char* buttonNames[] = {
  "UP", "DOWN", "MENU", "OK"
};

bool lastRaw[4];
bool stableState[4];

unsigned long lastChange[4];

const unsigned long debounceMs = 25;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("DitNode CTRL1 Button Diagnostic");
  Serial.println("KJ6GCS | Hardware Rev 0.1");
  Serial.println("================================");

  for (int i = 0; i < 4; i++) {
    pinMode(buttonPins[i], INPUT);

    lastRaw[i] = digitalRead(buttonPins[i]);
    stableState[i] = lastRaw[i];
    lastChange[i] = millis();

    Serial.printf(
      "[INIT] %s GPIO%d: %s\n",
      buttonNames[i],
      buttonPins[i],
      stableState[i] == HIGH
        ? "RELEASED" : "PRESSED"
    );
  }

  Serial.println("[READY] Press any button.");
}

void loop() {
  unsigned long now = millis();

  for (int i = 0; i < 4; i++) {
    bool raw = digitalRead(buttonPins[i]);

    if (raw != lastRaw[i]) {
      lastRaw[i] = raw;
      lastChange[i] = now;
    }

    if ((now - lastChange[i]) >= debounceMs) {
      if (raw != stableState[i]) {
        stableState[i] = raw;

        Serial.printf(
          "[BUTTON] %s: %s\n",
          buttonNames[i],
          raw == LOW ? "PRESSED" : "RELEASED"
        );
      }
    }
  }

  delay(1);
}