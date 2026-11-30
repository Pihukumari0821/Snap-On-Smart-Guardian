
#include <SPI.h>
#include <RF24.h>
#include <Wire.h>
#include <MPU6050.h>
#include <TinyGPSPlus.h>

// =================================================
// MACHINE 1 PINOUT
// =================================================

// nRF24
#define NRF_CE    4
#define NRF_CSN   5
#define NRF_SCK   18
#define NRF_MOSI  23
#define NRF_MISO  19

// MPU6050
#define MPU_SDA   21
#define MPU_SCL   22

// GPS NEO-6M
#define GPS_RX    16
#define GPS_TX    17

// SIM800L
#define SIM_RX    27
#define SIM_TX    26

// =================================================

RF24 radio(NRF_CE, NRF_CSN);
MPU6050 mpu;
TinyGPSPlus gps;

HardwareSerial GPSserial(2);
HardwareSerial SIMserial(1);

const byte address[6] = "M1DAT";

// Replace with your phone number before testing
const char PHONE_NUMBER[] = "YOUR_PHONE_NUMBER";

// =================================================
// DATA SENT THROUGH NRF24
// =================================================

struct SensorData {

  float accelX;
  float accelY;
  float accelZ;

  float gyroX;
  float gyroY;
  float gyroZ;

  uint8_t possibleFaint;
};

SensorData data;

// =================================================
// FAINT/FALL DETECTION
// =================================================

// These are prototype thresholds, not medical thresholds.

const float IMPACT_THRESHOLD = 2.5;
const float LOW_MOTION_THRESHOLD = 0.15;
const unsigned long IMMOBILE_TIME = 5000;

// Prevent repeated SMS
bool alertSent = false;

unsigned long possibleFallTime = 0;
bool possibleFall = false;

// =================================================
// SEND SMS
// =================================================

void sendAlertSMS() {

  Serial.println();
  Serial.println("******** ALERT ********");
  Serial.println("Possible faint/fall detected!");
  Serial.println("Sending SMS...");

  // Make sure SIM800L is available
  SIMserial.println("AT");
  delay(500);

  // SMS text mode
  SIMserial.println("AT+CMGF=1");
  delay(500);

  // Phone number
  SIMserial.print("AT+CMGS=\"");
  SIMserial.print(PHONE_NUMBER);
  SIMserial.println("\"");

  delay(1000);

  // Message
  SIMserial.println("ALERT: Possible faint/fall detected in Machine 1.");

  if (gps.location.isValid()) {

    SIMserial.print("Location: ");
    SIMserial.print(gps.location.lat(), 6);
    SIMserial.print(", ");
    SIMserial.println(gps.location.lng(), 6);

    SIMserial.print("Altitude: ");
    SIMserial.print(gps.altitude.meters());
    SIMserial.println(" m");

  } else {

    SIMserial.println("GPS location currently unavailable.");
  }

  // CTRL+Z
  SIMserial.write(26);

  delay(5000);

  Serial.println("SMS command completed.");
  Serial.println("************************");
}

// =================================================
// SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("       MACHINE 1 STARTING");
  Serial.println("================================");

  // MPU6050
  Wire.begin(MPU_SDA, MPU_SCL);

  mpu.initialize();

  if (mpu.testConnection()) {

    Serial.println("MPU6050: OK");

  } else {

    Serial.println("MPU6050: ERROR");
  }

  // GPS
  GPSserial.begin(
    9600,
    SERIAL_8N1,
    GPS_RX,
    GPS_TX
  );

  Serial.println("GPS: STARTED");

  // SIM800L
  SIMserial.begin(
    9600,
    SERIAL_8N1,
    SIM_RX,
    SIM_TX
  );

  Serial.println("SIM800L: STARTED");

  delay(1000);

  // NRF24 SPI
  SPI.begin(
    NRF_SCK,
    NRF_MISO,
    NRF_MOSI,
    NRF_CSN
  );

  // NRF24
  if (!radio.begin()) {

    Serial.println("NRF24: ERROR");

    while (1) {
      delay(1000);
    }
  }

  Serial.println("NRF24: OK");

  radio.setChannel(76);

  radio.setDataRate(RF24_250KBPS);

  radio.setPALevel(RF24_PA_LOW);

  radio.setRetries(5, 15);

  radio.openWritingPipe(address);

  radio.stopListening();

  Serial.println("================================");
  Serial.println("       MACHINE 1 READY");
  Serial.println("================================");
}

// =================================================
// LOOP
// =================================================

void loop() {

  // KEEP GPS UPDATED

  while (GPSserial.available()) {

    gps.encode(GPSserial.read());
  }

  // READ MPU6050

  int16_t ax, ay, az;
  int16_t gx, gy, gz;

  mpu.getMotion6(
    &ax,
    &ay,
    &az,
    &gx,
    &gy,
    &gz
  );

  data.accelX = ax / 16384.0;
  data.accelY = ay / 16384.0;
  data.accelZ = az / 16384.0;

  data.gyroX = gx / 131.0;
  data.gyroY = gy / 131.0;
  data.gyroZ = gz / 131.0;

  // CALCULATE TOTAL ACCELERATION

  float totalAccel = sqrt(
    data.accelX * data.accelX +
    data.accelY * data.accelY +
    data.accelZ * data.accelZ
  );

  // SIMPLE POSSIBLE FALL/FAINT DETECTION

  bool highImpact =
    totalAccel > IMPACT_THRESHOLD;

  bool veryLowMotion =
    totalAccel < LOW_MOTION_THRESHOLD;

  if (highImpact) {

    possibleFall = true;

    possibleFallTime = millis();

    Serial.println();
    Serial.println("!!! POSSIBLE IMPACT DETECTED !!!");
  }

  // If impact happened and person remains very still
  if (possibleFall && veryLowMotion) {

    if (millis() - possibleFallTime >= IMMOBILE_TIME) {

      data.possibleFaint = 1;

      Serial.println();
      Serial.println("!!! POSSIBLE FAINT/FALL !!!");

      // Send SMS only once
      if (!alertSent) {

        sendAlertSMS();

        alertSent = true;
      }

      possibleFall = false;
    }
  }

  // Reset after some time if movement resumes
  if (possibleFall &&
      millis() - possibleFallTime > 15000) {

    possibleFall = false;
  }

  // SEND SENSOR DATA THROUGH NRF24

  bool sent = radio.write(
    &data,
    sizeof(data)
  );

  // SERIAL MONITOR

  Serial.println("--------------------------------");

  if (sent) {

    Serial.println("NRF24: DATA SENT");

  } else {

    Serial.println("NRF24: SEND FAILED");
  }

  Serial.print("ACC X: ");
  Serial.print(data.accelX, 3);
  Serial.println(" g");

  Serial.print("ACC Y: ");
  Serial.print(data.accelY, 3);
  Serial.println(" g");

  Serial.print("ACC Z: ");
  Serial.print(data.accelZ, 3);
  Serial.println(" g");

  Serial.print("GYRO X: ");
  Serial.print(data.gyroX, 2);
  Serial.println(" deg/s");

  Serial.print("GYRO Y: ");
  Serial.print(data.gyroY, 2);
  Serial.println(" deg/s");

  Serial.print("GYRO Z: ");
  Serial.print(data.gyroZ, 2);
  Serial.println(" deg/s");

  Serial.print("Possible Faint: ");
  Serial.println(data.possibleFaint);

  if (gps.location.isValid()) {

    Serial.println("GPS: FIXED");

  } else {

    Serial.println("GPS: NO FIX");
  }

  Serial.println("--------------------------------");

  // Reset the flag after sending
  data.possibleFaint = 0;

  delay(500);
}
