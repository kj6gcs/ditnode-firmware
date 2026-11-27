/*
 * DitNode Key Input Test
 * Development milestone: v0.5.0-alpha
 * Copyright: Robby Wideman (KJ6GCS)
 */

#include <Arduino.h>

#define DIT_PIN 13
#define DAH_PIN 14

bool lastDit = HIGH;
bool lastDah = HIGH;

void setup() {

  Serial.begin(115200);
  delay(1500);

  pinMode(DIT_PIN, INPUT_PULLUP);
  pinMode(DAH_PIN, INPUT_PULLUP);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" DitNode Key Input Test");
  Serial.println(" v0.5.0-alpha development");
  Serial.println(" KJ6GCS");
  Serial.println("==============================");
  Serial.println("DIT GPIO: 13");
  Serial.println("DAH GPIO: 14");
  Serial.println("Ready for paddle input!");
}

void loop() {

  bool dit = digitalRead(DIT_PIN);
  bool dah = digitalRead(DAH_PIN);

  if (dit != lastDit) {

    if (dit == LOW) {
      Serial.println("[DIT] KEY_DOWN");
    } else {
      Serial.println("[DIT] KEY_UP");
    }

    lastDit = dit;
  }

  if (dah != lastDah) {

    if (dah == LOW) {
      Serial.println("[DAH] KEY_DOWN");
    } else {
      Serial.println("[DAH] KEY_UP");
    }

    lastDah = dah;
  }

  delay(1);
}