#include <SPI.h>
#include <LoRa.h>


#define SCK     18
#define MISO    19
#define MOSI    23
#define SS      5
#define RST     14
#define DIO0    26


#define LORA_FREQUENCY    433E6
#define LORA_BANDWIDTH    125E3
#define LORA_SPREADING    9
#define LORA_CODING_RATE  5
#define LORA_SYNC_WORD    0x12

#define INIT_TIMEOUT      5000
#define SEND_INTERVAL     5000   
#define LED_SEND          2

String nodeName = "Lora1";   // ID Pengirim //
unsigned long lastSendTime = 0;

bool initializeLora() {
  Serial.println("Initializing LoRa module...");
  SPI.begin(SCK, MISO, MOSI, SS);
  LoRa.setPins(SS, RST, DIO0);

  unsigned long startTime = millis();
  while ((millis() - startTime) < INIT_TIMEOUT) {
    if (LoRa.begin(LORA_FREQUENCY)) {
      LoRa.setSpreadingFactor(LORA_SPREADING);
      LoRa.setSignalBandwidth(LORA_BANDWIDTH);
      LoRa.setCodingRate4(LORA_CODING_RATE);
      LoRa.setSyncWord(LORA_SYNC_WORD);

      Serial.println("LoRa initialization successful!");
      return true;
    }

    Serial.println("Retrying LoRa init...");
    delay(500);
  }

  Serial.println("LoRa initialization failed after timeout!");
  return false;
}

void sendPacket(String message) {
  Serial.println("\n--- SENDING PACKET ---");
  Serial.println("Node: " + nodeName);
  Serial.println("Message: " + message);

  digitalWrite(LED_SEND, HIGH);
  LoRa.beginPacket();
  LoRa.print(nodeName + ":" + message);  // format data "Lora1:Hello"
  LoRa.endPacket();
  digitalWrite(LED_SEND, LOW);
}

void setup() {
  Serial.begin(115200);
  unsigned long startTime = millis();
  while (!Serial && (millis() - startTime) < 3000);

  Serial.println("\n\n=== LoRa Transmitter Starting ===");

  pinMode(LED_SEND, OUTPUT);
  digitalWrite(LED_SEND, LOW);

  if (initializeLora()) {
    Serial.println("LoRa Transmitter Ready");
    Serial.println("Frequency: " + String(LORA_FREQUENCY / 1E6) + " MHz");
    Serial.println("Spreading Factor: SF" + String(LORA_SPREADING));
    Serial.println("Bandwidth: " + String(LORA_BANDWIDTH / 1E3) + " kHz");
    Serial.println("Coding Rate: 4/" + String(LORA_CODING_RATE));
  } else {
    Serial.println("Failed to initialize LoRa. Please check connections and restart.");
  }
}

void loop() {
  unsigned long now = millis();
  if (now - lastSendTime >= SEND_INTERVAL) {
    // buat pesan, bisa sensor data atau counter
    String message = "Hello at " + String(now / 1000) + " sec";
    sendPacket(message);
    lastSendTime = now;
  }

  delay(10);
}
