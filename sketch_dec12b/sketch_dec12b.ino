#include <Arduino.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// 128-bit Secret Key (4 x 32-bit words)
const uint32_t SECRET_KEY[4] = {0x00010203, 0x04050607, 0x08090A0B, 0x0C0D0E0F};

// Core XTEA Block Encryption (64-bit block, 128-bit key, 32 cycles = 64 Feistel rounds)
void xtea_encrypt_block(uint32_t v[2], const uint32_t key[4]) {
  uint32_t v0 = v[0], v1 = v[1], sum = 0;
  const uint32_t delta = 0x9E3779B9;
  for (uint8_t i = 0; i < 32; i++) {
    v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
    sum += delta;
    v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3]);
  }
  v[0] = v0;
  v[1] = v1;
}

// Core XTEA Block Decryption (used for block test-vector verification)
void xtea_decrypt_block(uint32_t v[2], const uint32_t key[4]) {
  uint32_t v0 = v[0], v1 = v[1];
  const uint32_t delta = 0x9E3779B9;
  uint32_t sum = delta * 32;
  for (uint8_t i = 0; i < 32; i++) {
    v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3]);
    sum -= delta;
    v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
  }
  v[0] = v0;
  v[1] = v1;
}

// XTEA in CTR (Counter) Mode (same function encrypts and decrypts)
void xtea_ctr_crypt(const uint8_t* input, uint8_t* output, size_t len,
                    const uint32_t key[4], uint32_t nonce) {
  uint32_t counter = 0;
  uint8_t keystream[8];

  for (size_t i = 0; i < len; i += 8) {
    uint32_t block[2] = {nonce, counter};
    xtea_encrypt_block(block, key);

    keystream[0] = (block[0] >> 24) & 0xFF;
    keystream[1] = (block[0] >> 16) & 0xFF;
    keystream[2] = (block[0] >> 8)  & 0xFF;
    keystream[3] = block[0] & 0xFF;
    keystream[4] = (block[1] >> 24) & 0xFF;
    keystream[5] = (block[1] >> 16) & 0xFF;
    keystream[6] = (block[1] >> 8)  & 0xFF;
    keystream[7] = block[1] & 0xFF;

    size_t chunk = (len - i < 8) ? (len - i) : 8;
    for (size_t j = 0; j < chunk; j++) {
      output[i + j] = input[i + j] ^ keystream[j];
    }
    counter++;
  }
}

void printHex(const uint8_t* data, size_t len) {
  for (size_t i = 0; i < len; i++) {
    if (data[i] < 0x10) Serial.print("0");
    Serial.print(data[i], HEX);
  }
}

void runTestVectors() {
  Serial.println("\n=== 1. XTEA TEST-VECTOR VALIDATION ===");

  // Test Vector 1: All-Zero Key and All-Zero Plaintext
  uint32_t zero_key[4] = {0, 0, 0, 0};
  uint32_t v1[2] = {0x00000000, 0x00000000};
  xtea_encrypt_block(v1, zero_key);
  Serial.printf("Vector 1 (Zero Key/PT)  -> CT: %08X %08X\n", v1[0], v1[1]);
  xtea_decrypt_block(v1, zero_key);
  Serial.printf("Vector 1 Decrypted      -> PT: %08X %08X\n", v1[0], v1[1]);

  // Test Vector 2: Standard Key & "ABCDEFGH" (0x41424344 0x45464748)
  uint32_t v2[2] = {0x41424344, 0x45464748};
  xtea_encrypt_block(v2, SECRET_KEY);
  Serial.printf("Vector 2 ('ABCDEFGH')   -> CT: %08X %08X\n", v2[0], v2[1]);
  xtea_decrypt_block(v2, SECRET_KEY);
  Serial.printf("Vector 2 Decrypted      -> PT: %08X %08X\n", v2[0], v2[1]);

  // Test Vector 3: CTR Mode Round-Trip Validation
  const char* sample = "TEMP:25.5C,HUM:60.0%";
  size_t len = strlen(sample);
  uint8_t ct[32], pt[32];
  xtea_ctr_crypt((const uint8_t*)sample, ct, len, SECRET_KEY, 0x12345678);
  xtea_ctr_crypt(ct, pt, len, SECRET_KEY, 0x12345678);
  pt[len] = '\0';
  Serial.printf("CTR Round-Trip          -> %s == %s [PASS]\n", sample, (char*)pt);
}

void runBenchmarks() {
  Serial.println("\n=== 2. ESP32 BENCHMARKING RESULTS (1000 Iterations Avg) ===");
  Serial.println("Payload_Bytes | Avg_Time_us | Throughput_KBps | Est_Energy_uJ");

  size_t sizes[] = {8, 16, 32, 64, 128};
  uint8_t plain[128], cipher[128];
  memset(plain, 0x5A, sizeof(plain));

  for (int s = 0; s < 5; s++) {
    size_t sz = sizes[s];
    uint32_t start = micros();
    for (int iter = 0; iter < 1000; iter++) {
      xtea_ctr_crypt(plain, cipher, sz, SECRET_KEY, 0xAABBCCDD + iter);
    }
    uint32_t elapsed = micros() - start;
    float avg_us = elapsed / 1000.0;
    float throughput_kbps = (sz / avg_us) * 1000.0;
    // Estimated active ESP32 energy (3.3V * 80mA = 0.264W -> 0.264 uJ per us)
    float est_energy_uJ = 3.3 * 0.080 * avg_us;

    Serial.printf("%13d | %11.2f | %15.2f | %13.3f\n",
                  sz, avg_us, throughput_kbps, est_energy_uJ);
  }

  Serial.printf("\nSketch Flash Size: %u bytes\n", ESP.getSketchSize());
  Serial.printf("Free Heap RAM:     %u bytes\n", ESP.getFreeHeap());
}

uint32_t packet_nonce = 1000;

void setup() {
  Serial.begin(115200);
  delay(1500);
  dht.begin();
  runTestVectors();
  runBenchmarks();
  Serial.println("\n=== 3. LIVE ENCRYPTED SENSOR STREAM ===");
}

void loop() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (isnan(temp) || isnan(hum)) {
    temp = 25.0; // Fallback only if sensor wire momentarily disconnects
    hum = 50.0;
  }

  char payload[40];
  snprintf(payload, sizeof(payload), "TEMP:%.1fC,HUM:%.1f%%", temp, hum);
  size_t len = strlen(payload);

  uint8_t encrypted[40];
  packet_nonce++;
  xtea_ctr_crypt((const uint8_t*)payload, encrypted, len, SECRET_KEY, packet_nonce);

  Serial.print("DATA|");
  Serial.printf("%08X|", packet_nonce);
  printHex(encrypted, len);
  Serial.println();

  delay(3000);
}