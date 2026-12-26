#include <Arduino.h>
#include <IRsend.h>
#include <LaserTagCore.h>
#include <cstdint>

// ===== CONFIGURATION =====
const uint16_t IR_LED_PIN = D3;
const uint16_t TRIGGER_PIN = D4;

const String serverIP = "192.168.4.1";
const int port = 9999;

LasertagDevice device(serverIP, port);
IRsend irsend(IR_LED_PIN);

// ===== CALL METHODS =====
uint8_t calculate_checksum(uint8_t playerID){
  uint8_t upper_nibble = (playerID >> 4) & 0x0F;
  uint8_t under_nibble = playerID & 0x0F;
  return (upper_nibble + under_nibble) & 0x0F;
}

void shoot(uint8_t playerID){
  uint8_t checksum = calculate_checksum(playerID);
  uint16_t payload = ((uint16_t)playerID << 4) | (checksum & 0x0F);
  uint32_t necData = ((uint32_t)payload << 12 | (~payload & 0xFFF));

  Serial.println("Sending data via IR:");
  Serial.print("ID: ");
  Serial.println(playerID);
  Serial.print("ID (BIN): ");
  Serial.println(playerID, BIN);
  Serial.print("Chechsum: ");
  Serial.println(checksum & 0b1111, BIN);
  Serial.print("Payload: ");
  Serial.println(payload, BIN);
  Serial.print("necData: ");
  Serial.println(necData, BIN);
  Serial.println("");


  
  irsend.sendNEC(necData, 24);
  device.sendUDP(LasertagEvent::SHOOT, nullptr, 0);
  delay(30);
  irsend.sendNEC(necData, 24);
  delay(30);
  irsend.sendNEC(necData, 24);
  delay(100);
  Serial.println("Shot fired!\n\n");
}


// ===== SETUP & LOOP =====
void setup() {
  irsend.begin();
  Serial.begin(115200);
  Serial.println("ESP32-C3 gestartet!");

  pinMode(TRIGGER_PIN, INPUT_PULLUP);

  device.connectWifi();
  device.sync(LasertagDeviceType::PHASER);
}

void loop() {
  device.processUDP();
  
  if (digitalRead(TRIGGER_PIN) == LOW) {
    Serial.println("--- Trigger pressed ---");
    shoot(device.getID());
    delay(100);
    while(digitalRead(TRIGGER_PIN) == LOW);  // Warte auf Loslassen
    delay(10);
  }
}
