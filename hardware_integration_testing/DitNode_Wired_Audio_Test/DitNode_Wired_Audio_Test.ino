/*
 * DitNode Wired Audio Test
 * Development milestone: v0.5.0-alpha
 * Copyright: Robby Wideman (KJ6GCS)
 *
 * Hardware:
 * ESP32-WROOM-32
 * Adafruit TLV320DAC3100
 * TRS CW key input
 */

#include <Arduino.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include <Adafruit_TLV320DAC3100.h>
#include <math.h>

// =====================================
// PIN CONFIGURATION
// =====================================

#define DIT_PIN 13
#define DAH_PIN 14

#define DAC_RST 4

#define I2C_SDA 21
#define I2C_SCL 22

#define I2S_BCLK 26
#define I2S_WS   25
#define I2S_DOUT 27

// =====================================
// AUDIO CONFIGURATION
// =====================================

const uint32_t SAMPLE_RATE = 44100;
const float TONE_FREQ = 600.0;
const float AMPLITUDE = 4000.0;

const int BLOCK_FRAMES = 64;

int16_t audioBuffer[BLOCK_FRAMES * 2];

float phase = 0.0;
float envelope = 0.0;

const float phaseStep =
  2.0 * PI * TONE_FREQ / SAMPLE_RATE;

bool lastKeyState = false;

Adafruit_TLV320DAC3100 codec;
I2SClass i2s;

// =====================================
// ERROR HANDLING
// =====================================

void halt(const char* message) {
  Serial.print("[ERROR] ");
  Serial.println(message);

  while (true) {
    delay(1000);
  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" DitNode Wired Audio Test");
  Serial.println(" v0.5.0-alpha development");
  Serial.println(" KJ6GCS");
  Serial.println("==============================");

  pinMode(DIT_PIN, INPUT_PULLUP);
  pinMode(DAH_PIN, INPUT_PULLUP);

  // Hardware reset
  Serial.println("[DAC] Hardware reset");

  pinMode(DAC_RST, OUTPUT);
  digitalWrite(DAC_RST, LOW);
  delay(100);
  digitalWrite(DAC_RST, HIGH);
  delay(100);

  // Initialize I2C
  Serial.println("[I2C] Initializing");

  Wire.begin(I2C_SDA, I2C_SCL);

  if (!codec.begin()) {
    halt("DAC not detected over I2C");
  }

  Serial.println("[DAC] Detected successfully");

  codec.reset();
  delay(100);

  // Initialize ESP32 I2S
  Serial.println("[I2S] Initializing");

  i2s.setPins(
    I2S_BCLK,
    I2S_WS,
    I2S_DOUT
  );

  if (!i2s.begin(
        I2S_MODE_STD,
        SAMPLE_RATE,
        I2S_DATA_BIT_WIDTH_16BIT,
        I2S_SLOT_MODE_STEREO)) {

    halt("I2S initialization failed");
  }

  Serial.println("[I2S] Initialized");

  // Configure DAC interface
  if (!codec.setCodecInterface(
        TLV320DAC3100_FORMAT_I2S,
        TLV320DAC3100_DATA_LEN_16)) {

    halt("DAC interface configuration failed");
  }

  // Use bit clock as PLL input
  if (!codec.setCodecClockInput(
        TLV320DAC3100_CODEC_CLKIN_PLL) ||
      !codec.setPLLClockInput(
        TLV320DAC3100_PLL_CLKIN_BCLK)) {

    halt("DAC clock configuration failed");
  }

  if (!codec.setPLLValues(1, 2, 32, 0)) {
    halt("PLL configuration failed");
  }

  if (!codec.setNDAC(true, 16) ||
    !codec.setMDAC(true, 8) ||
    !codec.setDOSR(128)) {

    halt("DAC divider configuration failed");
  }

  if (!codec.powerPLL(true)) {
    halt("PLL power-up failed");
  }

  delay(100);

  // Enable left and right DAC channels
  if (!codec.setDACDataPath(
        true,
        true,
        TLV320_DAC_PATH_NORMAL,
        TLV320_DAC_PATH_NORMAL,
        TLV320_VOLUME_STEP_1SAMPLE)) {

    halt("DAC data path configuration failed");
  }

  // Route audio to analog mixers
  if (!codec.configureAnalogInputs(
        TLV320_DAC_ROUTE_MIXER,
        TLV320_DAC_ROUTE_MIXER,
        false, false, false, false)) {

    halt("Analog routing failed");
  }

  // Keep volume conservative
  if (!codec.setChannelVolume(false, -6.0) ||
      !codec.setChannelVolume(true, -6.0)) {

    halt("DAC volume configuration failed");
  }

  // Disable speaker amplifier
  codec.enableSpeaker(false);

  // Configure headphone output
  codec.configureHeadphoneDriver(
    true,
    true,
    TLV320_HP_COMMON_1_35V,
    false
  );

  codec.setHPLVolume(true, 0);
  codec.setHPRVolume(true, 0);

  codec.configureHPL_PGA(0, true);
  codec.configureHPR_PGA(0, true);

  // Unmute DAC
  if (!codec.setDACVolumeControl(
        false,
        false,
        TLV320_VOL_INDEPENDENT)) {

    halt("DAC unmute failed");
  }

  Serial.println("[DAC] Headphone output enabled");
  Serial.println("[AUDIO] Frequency: 600 Hz");
  Serial.println("[AUDIO] Ready");
  Serial.println("Press either paddle to generate tone.");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  bool dit = digitalRead(DIT_PIN) == LOW;
  bool dah = digitalRead(DAH_PIN) == LOW;

  bool keyDown = dit || dah;

  if (keyDown != lastKeyState) {

    Serial.println(
      keyDown ? "[KEY] DOWN" : "[KEY] UP"
    );

    lastKeyState = keyDown;
  }

  float target = keyDown ? 1.0 : 0.0;

  // Generate stereo audio
  for (int i = 0; i < BLOCK_FRAMES; i++) {

    // Smooth tone transitions to reduce clicks
    envelope += (target - envelope) * 0.01;

    int16_t sample = (int16_t)(
      sinf(phase) * AMPLITUDE * envelope
    );

    audioBuffer[i * 2] = sample;
    audioBuffer[i * 2 + 1] = sample;

    phase += phaseStep;

    if (phase >= 2.0 * PI) {
      phase -= 2.0 * PI;
    }
  }

  i2s.write(
    (uint8_t*)audioBuffer,
    sizeof(audioBuffer)
  );
}