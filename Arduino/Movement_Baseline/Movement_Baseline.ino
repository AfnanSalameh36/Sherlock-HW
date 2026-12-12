#include <Wire.h>
#include <Adafruit_VL53L0X.h>

const byte N = 6;

Adafruit_VL53L0X tof[N];

const byte xshut[N] = {
  26, 27, 28, 29, 30, 31
};

const byte address[N] = {
  0x30, 0x31, 0x32, 0x33, 0x34, 0x35
};

const char* names[N] = {
  "FRONT RIGHT",
  "FRONT CENTER",
  "FRONT LEFT",
  "REAR",
  "SIDE RIGHT",
  "SIDE LEFT"
};

bool ready[N] = {false};

unsigned long validCount[N] = {0};
unsigned long invalidCount[N] = {0};
unsigned long errorCount[N] = {0};

unsigned long roundNumber = 0;

// Check I2C communication
byte checkI2C(byte addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission();
}

// Disable one sensor
void disableSensor(byte i) {
  digitalWrite(xshut[i], LOW);
  pinMode(xshut[i], OUTPUT);
}

// Print measurement status
void printStatus(byte status) {
  switch (status) {
    case 0:
      Serial.print("VALID");
      break;

    case 1:
      Serial.print("SIGMA FAIL");
      break;

    case 2:
      Serial.print("SIGNAL FAIL");
      break;

    case 3:
      Serial.print("MIN RANGE FAIL");
      break;

    case 4:
      Serial.print("PHASE FAIL");
      break;

    case 5:
      Serial.print("HARDWARE FAIL");
      break;

    default:
      Serial.print("UNKNOWN STATUS");
      break;
  }
}

// Print statistics
void printSummary() {

  Serial.println();
  Serial.println("======== SUMMARY ========");

  for (byte i = 0; i < N; i++) {

    Serial.print(names[i]);

    Serial.print(" | Valid: ");
    Serial.print(validCount[i]);

    Serial.print(" | Invalid: ");
    Serial.print(invalidCount[i]);

    Serial.print(" | Errors: ");
    Serial.print(errorCount[i]);

    unsigned long total =
      validCount[i] +
      invalidCount[i] +
      errorCount[i];

    float success = 0;

    if (total > 0) {
      success = 100.0 * validCount[i] / total;
    }

    Serial.print(" | Success: ");
    Serial.print(success, 1);
    Serial.println("%");
  }

  Serial.println("=========================");
  Serial.println();
}

void setup() {

  Serial.begin(115200);

  // Disable all six sensors
  for (byte i = 0; i < N; i++) {
    disableSensor(i);
  }

  delay(500);

  Wire.begin();
  Wire.setClock(100000);
  Wire.setWireTimeout(25000, true);

  Serial.println();
  Serial.println("================================");
  Serial.println("SHERLOCK - 6 TOF DIAGNOSTIC");
  Serial.println("================================");

  Serial.print("SDA: ");
  Serial.println(digitalRead(20) ? "HIGH" : "LOW");

  Serial.print("SCL: ");
  Serial.println(digitalRead(21) ? "HIGH" : "LOW");

  Serial.println();
  Serial.println("INITIALIZING SENSORS...");
  Serial.println();

  byte readyCount = 0;

  for (byte i = 0; i < N; i++) {

    Serial.print(names[i]);
    Serial.print(" | XSHUT: ");
    Serial.print(xshut[i]);

    Serial.print(" | Address: 0x");
    Serial.print(address[i], HEX);

    Serial.print(" | ");

    // Enable only the next sensor
    pinMode(xshut[i], INPUT);

    delay(300);

    // Check default sensor address
    byte error = checkI2C(0x29);

    if (error != 0) {

      Serial.print("DEFAULT ADDRESS ERROR: ");
      Serial.println(error);

      disableSensor(i);
      continue;
    }

    // Initialize and assign address
    if (!tof[i].begin(address[i])) {

      Serial.println("INIT FAILED");

      disableSensor(i);
      continue;
    }

    // Verify new address
    error = checkI2C(address[i]);

    if (error != 0) {

      Serial.print("NEW ADDRESS ERROR: ");
      Serial.println(error);

      disableSensor(i);
      continue;
    }

    ready[i] = true;
    readyCount++;

    Serial.println("READY");

    delay(200);
  }

  Serial.println();
  Serial.print("SENSORS READY: ");
  Serial.print(readyCount);
  Serial.print("/");
  Serial.println(N);

  Serial.println("STARTING MEASUREMENTS...");
  delay(2000);
}

void loop() {

  roundNumber++;

  Serial.println();
  Serial.println("================================");

  Serial.print("ROUND: ");
  Serial.print(roundNumber);

  Serial.print(" | UPTIME: ");
  Serial.print(millis() / 1000);
  Serial.println(" sec");

  Serial.print("SDA: ");
  Serial.print(digitalRead(20) ? "HIGH" : "LOW");

  Serial.print(" | SCL: ");
  Serial.println(digitalRead(21) ? "HIGH" : "LOW");

  Serial.println("--------------------------------");

  for (byte i = 0; i < N; i++) {

    Serial.print(names[i]);
    Serial.print(" | ");

    if (!ready[i]) {
      Serial.println("NOT INITIALIZED");
      errorCount[i]++;
      continue;
    }

    // Check sensor communication
    byte error = checkI2C(address[i]);

    if (error != 0) {

      Serial.print("I2C ERROR: ");
      Serial.println(error);

      errorCount[i]++;

      delay(200);
      continue;
    }

    Wire.clearWireTimeoutFlag();

    VL53L0X_RangingMeasurementData_t measure = {};

    unsigned long startTime = millis();

    // Single distance measurement
    VL53L0X_Error apiError =
      tof[i].rangingTest(&measure, false);

    unsigned long duration =
      millis() - startTime;

    if (Wire.getWireTimeoutFlag()) {

      Serial.println("I2C TIMEOUT DURING MEASUREMENT");

      errorCount[i]++;

      delay(200);
      continue;
    }

    if (apiError != VL53L0X_ERROR_NONE) {

      Serial.print("API ERROR: ");
      Serial.println((int)apiError);

      errorCount[i]++;

      delay(200);
      continue;
    }

    Serial.print("I2C: OK");

    Serial.print(" | Status: ");
    Serial.print(measure.RangeStatus);

    Serial.print(" - ");
    printStatus(measure.RangeStatus);

    if (measure.RangeStatus == 0) {

      validCount[i]++;

      Serial.print(" | Distance: ");
      Serial.print(measure.RangeMilliMeter / 10.0, 1);
      Serial.print(" cm");

    } else {

      invalidCount[i]++;

      Serial.print(" | Distance: INVALID");
    }

    Serial.print(" | Signal: ");
    Serial.print(
      measure.SignalRateRtnMegaCps / 65536.0, 3
    );

    Serial.print(" | Ambient: ");
    Serial.print(
      measure.AmbientRateRtnMegaCps / 65536.0, 3
    );

    Serial.print(" | Time: ");
    Serial.print(duration);
    Serial.println(" ms");

    // Wait before measuring next sensor
    delay(200);
  }

  // Print statistics every 10 rounds
  if (roundNumber % 10 == 0) {
    printSummary();
  }

  // Wait before next round
  delay(2000);
}