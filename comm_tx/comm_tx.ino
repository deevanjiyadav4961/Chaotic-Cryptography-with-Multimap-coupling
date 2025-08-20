// TRANSMITTER CODE
#include "Chaos.h"
#include "Keys.h"
#include <Arduino.h>

// Control characters
#define FLAG_START_KEY 0xFF
#define FLAG_END_KEY 0xFF
#define FLAG_START_MSG 0xFE
#define FLAG_END_MSG 0xFE
#define ESCAPE_CHAR 0xFD
#define MESSAGE_START 0x01
#define MESSAGE_END 0x02
#define KEY_START 0x03
#define KEY_END 0x04

// Flag to prevent multiple key generations
volatile bool bitstream_initialized = false;

void encryptMessage(const uint8_t* msg, size_t msgLen, uint8_t* output) {
  Serial.print("Encrypting message of length: ");
  Serial.println(msgLen);

  for (size_t i = 0; i < msgLen; i++) {
    // Get byte from chaotic stream
    uint8_t chaosByte = getByte(i % 32);  // 32 bytes = 256 bits

    // XOR with message
    output[i] = msg[i] ^ chaosByte;

    // Key hopping every 256 bits (32 bytes)
    if ((i + 1) % 32 == 0 && (i + 1) < msgLen) {
      Serial.print("Key hop at position: ");
      Serial.println(i + 1);
      updateKeys();
      generateChaoticBitstream();  // Generate new bitstream
    }
  }
}

// Send byte with proper escaping for control characters
void sendByte(uint8_t b) {
  // If the byte matches one of our control characters, escape it
  if (b == FLAG_START_KEY || b == FLAG_END_KEY || b == FLAG_START_MSG || b == FLAG_END_MSG || b == ESCAPE_CHAR) {
    Serial.write(ESCAPE_CHAR);  // Send escape character
    Serial.write(b ^ 0x20);     // XOR with 0x20 to create escaped version
  } else {
    Serial.write(b);  // Send byte as-is
  }
}

// Send a buffer with proper escaping
void sendBuffer(const uint8_t* buffer, size_t length) {
  for (size_t i = 0; i < length; i++) {
    sendByte(buffer[i]);
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  // while (!Serial);  // Wait for serial connection
  Serial.println("Transmitter starting...");

  generateKeys();
  Serial.println("Keys generated");
  float startTime = millis(); 
  generateChaoticBitstream();
  float endTime = millis();
  Serial.println("Chaotic bitstream generated");
  Serial.print("Time taken = ");
  Serial.print(endTime - startTime);
  Serial.println(" ms");
  bitstream_initialized = true;
  

  uint8_t keyData[32];
  serializeInitialCondition(keyData);
  Serial.println("Keys serialized");

  // Send keys to receiver with proper framing
  Serial.write(FLAG_START_KEY);  // Start flag
  Serial.write(KEY_START);       // Key packet marker
  sendBuffer(keyData, 32);       // Send key data with escaping
  Serial.write(FLAG_END_KEY);    // End flag
  Serial.write(KEY_END);         // Key packet end marker
  Serial.println("Keys sent to receiver");
}

void loop() {
  if (Serial.available()) {
    // Read a message with timeout to avoid partial reads
    String message = Serial.readStringUntil('\n');

    if (message.length() > 0) {
      Serial.print("Received message to encrypt: ");
      Serial.println(message);

      // Allocate buffer on heap for larger messages
      uint8_t* ciphertext = new uint8_t[message.length()];
      if (!ciphertext) {
        Serial.println("Memory allocation failed!");
        return;
      }

      // Encrypt the message
      encryptMessage((uint8_t*)message.c_str(), message.length(), ciphertext);

      
      Serial.print("Encrypted Message: ");
      // Send encrypted message with proper framing
      Serial.write(FLAG_START_MSG);              // Message start flag
      Serial.write(MESSAGE_START);               // Message packet marker
      sendBuffer(ciphertext, message.length());  // Send with escaping
      Serial.write(FLAG_END_MSG);                // Message end flag
      Serial.write(MESSAGE_END);                 // Message packet end marker
      Serial.println("");
      Serial.println("Encrypted message sent");

      // Free memory
      delete[] ciphertext;
    }
  }

  // Small delay to prevent CPU hogging
  delay(10);
}
