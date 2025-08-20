// RECEIVER CODE
#include "Chaos.h"
#include "Keys.h"
#include <Arduino.h>

// RECEIVER CODE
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

void decryptMessage(uint8_t* ciphertext, size_t msgLen, uint8_t* output) {
  Serial.print("Decrypting message of length: ");
  Serial.println(msgLen);

  for (size_t i = 0; i < msgLen; i++) {
    // Get byte from chaotic stream - MUST match transmitter's logic
    uint8_t chaosByte = getByte(i % 32);  // 32 bytes = 256 bits

    // XOR with ciphertext
    output[i] = ciphertext[i] ^ chaosByte;

    // Key hopping every 256 bits (32 bytes) - MUST match transmitter's logic
    if ((i + 1) % 32 == 0 && (i + 1) < msgLen) {
      Serial.print("Key hop at position: ");
      Serial.println(i + 1);
      updateKeys();
      generateChaoticBitstream();  // Generate new bitstream
    }
  }
}

void setup() {
  Serial.begin(9600);
  while (!Serial)
    ;  // Wait for serial connection

  Serial.println("Receiver starting...");
}


void loop() {
  static enum {
    WAIT_FOR_FLAG,
    READ_PACKET_TYPE,
    RECEIVE_KEY,
    RECEIVE_MSG
  } state = WAIT_FOR_FLAG;

  static uint8_t keyBuffer[32];
  static uint8_t msgBuffer[256];  // Adjust based on max expected message size
  static size_t bytePos = 0;
  static unsigned long lastStateChange = 0;
  static int debugCounter = 0;
  static bool escapeNext = false;  // Flag for handling escaped bytes

  // Print state every 3 seconds for debugging
  if (millis() - lastStateChange > 3000) {
    debugCounter++;
    if (debugCounter % 10 == 0) {  // Only print every 30 seconds to reduce noise
      Serial.print("Current state: ");
      switch (state) {
        case WAIT_FOR_FLAG: Serial.println("WAIT_FOR_FLAG"); break;
        case READ_PACKET_TYPE: Serial.println("READ_PACKET_TYPE"); break;
        case RECEIVE_KEY: Serial.println("RECEIVE_KEY"); break;
        case RECEIVE_MSG: Serial.println("RECEIVE_MSG"); break;
      }
      Serial.print("Bytes in buffer: ");
      Serial.println(bytePos);
    }
    lastStateChange = millis();
  }

  // Process serial data with proper timeout handling
  while (Serial.available()) {
    uint8_t c = Serial.read();

    // Handle escape sequences
    if (escapeNext) {
      c = c ^ 0x20;  // XOR to get original value
      escapeNext = false;

      // Process the unescaped byte according to state
      switch (state) {
        case RECEIVE_KEY:
          if (bytePos < 32) {
            keyBuffer[bytePos++] = c;
          }
          break;

        case RECEIVE_MSG:
          if (bytePos < sizeof(msgBuffer)) {
            msgBuffer[bytePos++] = c;
          }
          break;
      }

      continue;  // Skip rest of loop for this byte
    }

    // Check for escape character
    if (c == ESCAPE_CHAR) {
      escapeNext = true;
      continue;
    }

    // State machine
    switch (state) {
      case WAIT_FOR_FLAG:
        if (c == FLAG_START_KEY || c == FLAG_START_MSG) {
          Serial.print("Flag received: 0x");
          Serial.println(c, HEX);
          state = READ_PACKET_TYPE;
          lastStateChange = millis();
        }
        break;

      case READ_PACKET_TYPE:
        if (c == KEY_START) {
          Serial.println("Key packet starting");
          state = RECEIVE_KEY;
          bytePos = 0;
        } else if (c == MESSAGE_START) {
          Serial.println("=======================X=======================");
          Serial.println("Message packet starting");
          state = RECEIVE_MSG;
          bytePos = 0;
        } else {
          Serial.print("Unknown packet type: 0x");
          Serial.println(c, HEX);
          state = WAIT_FOR_FLAG;
        }
        lastStateChange = millis();
        break;

      case RECEIVE_KEY:
        if (c == FLAG_END_KEY) {
          // Check next byte for KEY_END
          if (Serial.available() && Serial.peek() == KEY_END) {
            Serial.read();  // Consume KEY_END byte

            Serial.print("Key packet complete, bytes: ");
            Serial.println(bytePos);

            if (bytePos == 32) {
              // Process received key
              bool keyResult = deserializeInitialCondition(keyBuffer);
              Serial.print("Key deserialization: ");
              Serial.println(keyResult ? "SUCCESS" : "FAILED");

              if (keyResult) {
                // Initial chaotic bitstream generation
                generateChaoticBitstream();
                bitstream_initialized = true;
                Serial.println("Chaotic bitstream generated");
              }
            } else {
              Serial.print("Incorrect key length: ");
              Serial.println(bytePos);
            }
          }
          state = WAIT_FOR_FLAG;
          lastStateChange = millis();
        } else if (bytePos < 32) {
          keyBuffer[bytePos++] = c;
        }
        break;

      case RECEIVE_MSG:
        if (c == FLAG_END_MSG) {
          // Check next byte for MESSAGE_END
          if (Serial.available() && Serial.peek() == MESSAGE_END) {
            Serial.read();  // Consume MESSAGE_END byte

            Serial.print("Message packet complete, bytes: ");
            Serial.println(bytePos);

            // Process complete message
            if (bytePos > 0) {
              // Allocate buffer on heap for larger messages
              uint8_t* plaintext = new uint8_t[bytePos];
              if (!plaintext) {
                Serial.println("Memory allocation failed!");
                state = WAIT_FOR_FLAG;
                break;
              }

              decryptMessage(msgBuffer, bytePos, plaintext);

              // Output decrypted message
              Serial.print("Decrypted: ");
              Serial.write(plaintext, bytePos);
              Serial.println();

              // Free memory
              delete[] plaintext;
            }
          }
          state = WAIT_FOR_FLAG;
          lastStateChange = millis();
        } else if (bytePos < sizeof(msgBuffer)) {
          msgBuffer[bytePos++] = c;
        } else {
          // Message too long
          Serial.println("Message overflow!");
          state = WAIT_FOR_FLAG;
          lastStateChange = millis();
        }
        break;
    }
  }

  // Small delay to prevent CPU hogging
  delay(10);
}