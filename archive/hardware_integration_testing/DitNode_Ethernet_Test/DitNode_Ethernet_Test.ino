/*
 * DitNode Ethernet Hardware Test
 * Development milestone: v0.5.0-alpha
 * Hardware: ESP32 + HW-243 W5500
 * Copyright: Robby Wideman (KJ6GCS)
 */

#include <Arduino.h>
#include <ETH.h>
#include <SPI.h>
#include <Network.h>

// W5500 SPI configuration
#define ETH_PHY_TYPE ETH_PHY_W5500
#define ETH_PHY_ADDR 1

#define ETH_CS   5
#define ETH_IRQ  33
#define ETH_RST  32

#define SPI_SCK  18
#define SPI_MISO 19
#define SPI_MOSI 23

#define SPI_FREQ 10

// Ethernet event handler
void onEvent(arduino_event_id_t event) {
  switch (event) {

    case ARDUINO_EVENT_ETH_START:
      Serial.println("[ETH] Started");
      ETH.setHostname("ditnode-test");
      break;

    case ARDUINO_EVENT_ETH_CONNECTED:
      Serial.println("[ETH] Cable connected");
      break;

    case ARDUINO_EVENT_ETH_GOT_IP:
      Serial.println("[ETH] Network ready!");
      Serial.print("MAC Address: ");
      Serial.println(ETH.macAddress());
      Serial.print("IP Address: ");
      Serial.println(ETH.localIP());
      Serial.print("Subnet Mask: ");
      Serial.println(ETH.subnetMask());
      Serial.print("Gateway: ");
      Serial.println(ETH.gatewayIP());
      Serial.print("Link Speed: ");
      Serial.print(ETH.linkSpeed());
      Serial.println(" Mbps");
      break;

    case ARDUINO_EVENT_ETH_LOST_IP:
      Serial.println("[ETH] IP address lost");
      break;

    case ARDUINO_EVENT_ETH_DISCONNECTED:
      Serial.println("[ETH] Cable disconnected");
      break;

    case ARDUINO_EVENT_ETH_STOP:
      Serial.println("[ETH] Stopped");
      break;

    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" DitNode Ethernet Test");
  Serial.println(" v0.5.0-alpha development");
  Serial.println(" KJ6GCS");
  Serial.println("==============================");

  Network.onEvent(onEvent);

  Serial.println("[SPI] Initializing...");

  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI);

  Serial.println("[ETH] Initializing W5500...");

  if (!ETH.begin(
        ETH_PHY_TYPE,
        ETH_PHY_ADDR,
        ETH_CS,
        ETH_IRQ,
        ETH_RST,
        SPI,
        SPI_FREQ)) {

    Serial.println("[ERROR] W5500 initialization failed!");
    return;
  }

  Serial.println("[ETH] Initialization successful");
  Serial.println("[ETH] Waiting for network...");
}

void loop() {
  delay(1000);
}