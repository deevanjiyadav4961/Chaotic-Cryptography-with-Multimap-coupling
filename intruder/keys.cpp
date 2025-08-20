#include "Keys.h"

initial_condition ic;

void printInitialValues() {
  Serial.println("Initial Condition Values:");
  Serial.print("x = ");
  Serial.println(ic.x, 6);
  Serial.print("y = ");
  Serial.println(ic.y, 6);
  Serial.print("hx = ");
  Serial.println(ic.hx, 6);
  Serial.print("hy = ");
  Serial.println(ic.hy, 6);
  Serial.print("lx = ");
  Serial.println(ic.lx, 6);
  Serial.print("ly = ");
  Serial.println(ic.ly, 6);
  Serial.print("lz = ");
  Serial.println(ic.lz, 6);
  Serial.println();
}


//Wrong Unique Updation Function
void updateKeys() {  
  Serial.println("Keys Hopped");
  ic.x ^= ic.y << 3;
  ic.y ^= ic.hx >> 6;
  ic.hx = (ic.hx * ic.hx + ic.lx + 12) & 0xFFFF;
  ic.hy = (ic.hy ^ (ic.ly << 1)) + 21;
  ic.lx = ((ic.lx + ic.lz * 4) ^ (ic.x >> 1)) & 0xFFFF;
  ic.ly = ((ic.ly ^ ic.y) + (ic.hx >> 2)) & 0xFFFF;
  ic.lz = (ic.lz ^ (ic.lx << 1) ^ (ic.hy >> 2)) & 0xFFFF;

  printInitialValues();
}

void generateKeys() {
  ic.x = ESP.random();
  ic.y = ESP.random();
  ic.hx = ESP.random();
  ic.hy = ESP.random();
  ic.lx = ESP.random();
  ic.ly = ESP.random();
  ic.lz = ESP.random();

  printInitialValues();
}

String uint32ToBinaryString(uint32_t value) {
  String binStr = "";
  for (int i = 31; i >= 0; i--) {
    binStr += ((value >> i) & 1) ? '1' : '0';
  }
  return binStr;
}

uint32_t binaryStringToUint32(const String& binStr, int startIndex) {
  uint32_t result = 0;
  for (int i = 0; i < 32; i++) {
    result <<= 1;
    if (binStr.charAt(startIndex + i) == '1') result |= 1;
  }
  return result;
}

// Returns packed 32-byte binary data with checksum
void serializeInitialCondition(uint8_t* output) {
  uint32_t values[7] = { ic.x, ic.y, ic.hx, ic.hy, ic.lx, ic.ly, ic.lz };

  // Pack 7x32 bits = 224 bits (28 bytes)
  for (int i = 0; i < 7; i++) {
    output[i * 4] = (values[i] >> 24) & 0xFF;
    output[i * 4 + 1] = (values[i] >> 16) & 0xFF;
    output[i * 4 + 2] = (values[i] >> 8) & 0xFF;
    output[i * 4 + 3] = values[i] & 0xFF;
  }

  // Calculate checksum (simple example - a more robust hash would be better)
  uint32_t checksum = 0;
  for (int i = 0; i < 7; i++) {
    checksum ^= values[i];
    checksum = (checksum << 5) | (checksum >> 27);  // Rotate left by 5
  }

  // Store checksum in last 4 bytes
  output[28] = (checksum >> 24) & 0xFF;
  output[29] = (checksum >> 16) & 0xFF;
  output[30] = (checksum >> 8) & 0xFF;
  output[31] = checksum & 0xFF;
}

// Takes 32-byte binary input with checksum verification
bool deserializeInitialCondition(const uint8_t* input) {
  uint32_t values[7];

  // Extract the 7 values
  for (int i = 0; i < 7; i++) {
    values[i] = (input[i * 4] << 24) | (input[i * 4 + 1] << 16) | (input[i * 4 + 2] << 8) | input[i * 4 + 3];
  }

  // Extract stored checksum
  uint32_t storedChecksum = (input[28] << 24) | (input[29] << 16) | (input[30] << 8) | input[31];

  // Recalculate checksum
  uint32_t calculatedChecksum = 0;
  for (int i = 0; i < 7; i++) {
    calculatedChecksum ^= values[i];
    calculatedChecksum = (calculatedChecksum << 5) | (calculatedChecksum >> 27);
  }

  // Verify checksum
  if (storedChecksum != calculatedChecksum) {
    return false;  // Checksum mismatch
  }

  // If checksum matches, update the initial conditions
  ic.x = values[0];
  ic.y = values[1];
  ic.hx = values[2];
  ic.hy = values[3];
  ic.lx = values[4];
  ic.ly = values[5];
  ic.lz = values[6];

  return true;  // Successful deserialization
}