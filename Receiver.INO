#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Pin LoRa untuk TTGO LoRa32 433 MHz
#define SS      18
#define RST     14
#define DIO0    26

// Konfigurasi LoRa
#define LORA_FREQUENCY    433E6
#define LORA_BANDWIDTH    125E3
#define LORA_SPREADING    9
#define LORA_CODING_RATE  5
#define LORA_SYNC_WORD    0x12

#define INIT_TIMEOUT      5000    
#define RECEIVE_TIMEOUT   10000   // 10 detik tanpa data
#define PROCESS_INTERVAL_SEC 5    

#define LED_RECEIVE       2

// Konfigurasi OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Variabel global
unsigned long lastReceiveTime = 0;
unsigned long lastProcessTimeSec = 0;
bool isLoraInitialized = false;

const String ALLOWED_NODE = "Repeater1";

// === Inisialisasi LoRa ===
bool initializeLora() {
  Serial.println("Initializing LoRa module...");

  pinMode(RST, OUTPUT);
  digitalWrite(RST, LOW);
  delay(20);
  digitalWrite(RST, HIGH);
  delay(20);

  LoRa.setPins(SS, RST, DIO0); 
  SPI.begin(5, 19, 27, SS); // SCK=5, MISO=19, MOSI=27, SS=18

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

// === Proses Paket ===
void processPacket(String nodeId, String payload, int rssi, float snr) {
  if (nodeId != ALLOWED_NODE) {
    Serial.println("⚠️ Paket ditolak! Node ID tidak sesuai.");
    return; // abaikan paket dari node lain
  }

  Serial.println("\n----- PACKET RECEIVED -----");
  Serial.println("Node ID : " + nodeId);
  Serial.println("Payload : " + payload);
  Serial.println("RSSI    : " + String(rssi) + " dBm");
  Serial.println("SNR     : " + String(snr) + " dB");
}

void setup() {
  Serial.begin(115200);
  unsigned long startTime = millis();
  while (!Serial && (millis() - startTime) < 3000);

  Serial.println("\n\n=== LoRa Receiver with Node ID ===");

  pinMode(LED_RECEIVE, OUTPUT);
  digitalWrite(LED_RECEIVE, LOW);

  // === Inisialisasi OLED ===
  Wire.begin(21, 22);  // SDA=21, SCL=22 untuk TTGO
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); 
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("OLED Ready");
  display.display();
  delay(1000);

  // === Inisialisasi LoRa ===
  isLoraInitialized = initializeLora();

  if (isLoraInitialized) {
    Serial.println("LoRa Ready to Receive");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("LoRa Ready");
    display.setCursor(0, 10);
    display.print("Freq: ");
    display.print(LORA_FREQUENCY / 1E6);
    display.println(" MHz");
    display.display();
  } else {
    Serial.println("Failed to initialize LoRa!");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("LoRa Init FAIL");
    display.display();
  }
}

void loop() {
  if (!isLoraInitialized) {
    static unsigned long lastRetryTime = 0;
    if (millis() - lastRetryTime > 5000) {
      lastRetryTime = millis();
      isLoraInitialized = initializeLora();
    }
    return;
  }

  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    digitalWrite(LED_RECEIVE, HIGH);

    // Baca paket
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }

    int rssi = LoRa.packetRssi();
    float snr = LoRa.packetSnr();

    // === Pecah Node ID dan Payload ===
    int separatorIndex = incoming.indexOf(':');
    String nodeId = "Unknown";
    String payload = incoming;

    if (separatorIndex != -1) {
      nodeId = incoming.substring(0, separatorIndex);
      payload = incoming.substring(separatorIndex + 1);
    }

    // === Filter hanya Node ID yang diizinkan ===
    if (nodeId == ALLOWED_NODE) {
      // Tampilkan ke OLED
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("From: " + nodeId);
      display.setCursor(0, 10);
      display.println(payload);
      display.setCursor(0, 30);
      display.print("RSSI: ");
      display.print(rssi);
      display.setCursor(0, 40);
      display.print("SNR: ");
      display.print(snr, 1);
      display.display();

      // Kirim ke Serial (interval 5 detik)
      unsigned long currentTimeSec = millis() / 1000;
      if (currentTimeSec - lastProcessTimeSec >= PROCESS_INTERVAL_SEC) {
        processPacket(nodeId, payload, rssi, snr);
        lastProcessTimeSec = currentTimeSec;
      }
    } else {
      Serial.println("❌ Paket dari " + nodeId + " ditolak (bukan " + ALLOWED_NODE + ")");
    }

    lastReceiveTime = millis();
    digitalWrite(LED_RECEIVE, LOW);
  }

  if (millis() - lastReceiveTime > RECEIVE_TIMEOUT && lastReceiveTime > 0) {
    Serial.println("No packets received for " + String(RECEIVE_TIMEOUT / 1000) + " seconds");
    lastReceiveTime = millis();
  }

  delay(10);
}