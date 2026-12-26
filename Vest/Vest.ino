#include <Arduino.h>
#include <IRrecv.h>
#include <LaserTagCore.h>
#include <IRutils.h>

const uint16_t PIN = D4;
IRrecv irrecv(PIN);
decode_results results;

String serverIP = "192.168.4.1";
int port = 9999;

LasertagDevice device(serverIP, port);


void setup() {
  Serial.begin(115200);
  Serial.println("Start");
  irrecv.enableIRIn();
  irrecv.setTolerance(45);

  device.connectWifi();
  device.sync(LasertagDeviceType::VEST);
}

void loop() {
  device.processUDP();

  if (irrecv.decode(&results)){
    Serial.println("--- DATA RECIEVED ---");
    Serial.println("+ Meta +");
    Serial.print("Value: ");
    Serial.println((results.value >> 0), BIN);
    Serial.print("Bits: ");
    Serial.println(results.bits);

    Serial.println("+ Invertion +");
    uint16_t payload = (results.value >> 12) & 0xFFF;
    uint16_t inv_payload = results.value & 0xFFF;

    Serial.print("Payload: ");
    Serial.println(payload, BIN);
    Serial.print("Inverted Payload: ");
    Serial.println(~inv_payload & 0xFFF, BIN);

    if (payload == ((~inv_payload) & 0xFFF)){

      uint8_t transmitted_checksum = payload & 0b1111;
      uint8_t data = payload >> 4;

      uint8_t calculated_checksum = ((data & 0b1111) + ((data >> 4) & 0b1111) & 0b1111);

      Serial.println("+ Checksum +");
      Serial.print("Recieved Checksum: ");
      Serial.println(transmitted_checksum, BIN);
      Serial.print("Expected Checksum: ");
      Serial.println(calculated_checksum, BIN);

      Serial.println("+ Data +");
      Serial.print("Data (DEC): ");
      Serial.println(data, DEC);
      Serial.print("Data (BIN): ");
      Serial.println(data, BIN);

      if (calculated_checksum == transmitted_checksum && results.bits == 24){
        Serial.print("Checksum checks out! (");
        Serial.print(calculated_checksum, BIN);
        Serial.println(")");
        // ===== Send UDP =====
        device.sendUDP(LasertagEvent::GOT_HIT, &data, 1);
        delay(300);
      }else {
        Serial.println("Checksum doesn't check out!");
      }
    }else {
      Serial.println("The inverted and uninverted data doesn't match");
    }

    
    if(results.decode_type == -1){
      Serial.println("+ Transmission Debug +");
      Serial.println(resultToSourceCode(&results));
      Serial.print("Type: ");
      Serial.println(results.decode_type);
    }

    Serial.println("\n\n");

    irrecv.resume();
  }

}
