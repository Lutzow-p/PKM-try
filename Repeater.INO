#include <SPI.h>
#include <LoRa.h>

// Pin definisi (sesuaikan dengan modul kamu)
#define SCK     18
#define MISO    19
#define MOSI    23
#define SS      5
#define RST     14
#define DIO0    26

// LoRa parameter
#define LORA_FREQUENCY    433E6
#define LORA_BANDWIDTH    125E3
#define LORA_SPREADING    9
#define LORA_CODING_RATE  5
#define LORA_SYNC_WORD    0x12

#define INIT_TIMEOUT      5000
#define LED_SEND          2

// Identitas repeater
String repeaterID = "Repeater1";   

// Daftar node yang diijinkan
const char* KNOWN_NODES[] = {"Lora1"};
const int NUM_NODES = 1;   // ubah ke 1 karena hanya "Lora1"

// Inisialisasi LoRa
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

// cek apakah pengirim termasuk node yang dikenal
bool isKnownNode(String packet) {
  int separatorIndex = packet.indexOf(':');
  if (separatorIndex == -1) return false;
  String nodeId = packet.substring(0, separatorIndex);

  for (int i = 0; i < NUM_NODES; i++) {
    if (nodeId == KNOWN_NODES[i]) {
      return true;
    }
  }
  return false;
}

// fungsi forward dengan identitas repeater
void forwardPacket(String incoming) {
  digitalWrite(LED_SEND, HIGH);
  String newMessage = repeaterID + ":" + incoming; // ID Repeater1 ditambahkan

  LoRa.beginPacket();
  LoRa.print(newMessage);
  LoRa.endPacket();

  Serial.println("[FORWARD] " + newMessage);
  digitalWrite(LED_SEND, LOW);
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("\n\n=== LoRa Repeater Starting ===");

  pinMode(LED_SEND, OUTPUT);
  digitalWrite(LED_SEND, LOW);

  if (initializeLora()) {
    Serial.println("LoRa Repeater Ready");
    Serial.println("Frequency: " + String(LORA_FREQUENCY / 1E6) + " MHz");
    Serial.println("Spreading Factor: SF" + String(LORA_SPREADING));
    Serial.println("Bandwidth: " + String(LORA_BANDWIDTH / 1E3) + " kHz");
    Serial.println("Coding Rate: 4/" + String(LORA_CODING_RATE));
    Serial.println("Repeater ID: " + repeaterID);
  } else {
    Serial.println("Failed to initialize LoRa. Please check connections and restart.");
  }
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }

    Serial.println("[RX] " + incoming);

    if (isKnownNode(incoming)) {
      forwardPacket(incoming);  // diteruskan dengan ID Repeater1
    } else {
      Serial.println("⚠️ Pesan dari node tidak dikenal, diabaikan.");
    }
  }
}
