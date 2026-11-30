
#include <SPI.h>
#include <RF24.h>

// =================================================
// RECEIVER NRF24 PINOUT
// =================================================

#define NRF_CE    14
#define NRF_CSN   25

#define NRF_SCK   18
#define NRF_MOSI  23
#define NRF_MISO  19

// =================================================

RF24 radio(NRF_CE, NRF_CSN);

const byte address[6] = "M1DAT";

// =================================================
// SAME PACKET AS TRANSMITTER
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
// SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("          NRF RECEIVER");
  Serial.println("================================");

  // SPI
  SPI.begin(
    NRF_SCK,
    NRF_MISO,
    NRF_MOSI,
    NRF_CSN
  );

  // NRF
  if (!radio.begin()) {

    Serial.println("NRF24: NOT FOUND");

    while (1) {
      delay(1000);
    }
  }

  Serial.println("NRF24: FOUND");

  radio.setChannel(76);

  radio.setDataRate(RF24_250KBPS);

  radio.setPALevel(RF24_PA_LOW);

  radio.openReadingPipe(
    0,
    address
  );

  radio.startListening();

  Serial.println("================================");
  Serial.println("WAITING FOR MACHINE 1...");
  Serial.println("================================");
}

// =================================================
// LOOP
// =================================================

void loop() {

  if (radio.available()) {

    radio.read(
      &data,
      sizeof(data)
    );

    Serial.println();
    Serial.println("================================");
    Serial.println("       MACHINE 1 DATA");
    Serial.println("================================");

    // ACCELEROMETER
    Serial.println();
    Serial.println("ACCELEROMETER");

    Serial.print("X: ");
    Serial.print(data.accelX, 3);
    Serial.println(" g");

    Serial.print("Y: ");
    Serial.print(data.accelY, 3);
    Serial.println(" g");

    Serial.print("Z: ");
    Serial.print(data.accelZ, 3);
    Serial.println(" g");

    // GYROSCOPE
    Serial.println();
    Serial.println("GYROSCOPE");

    Serial.print("X: ");
    Serial.print(data.gyroX, 2);
    Serial.println(" deg/s");

    Serial.print("Y: ");
    Serial.print(data.gyroY, 2);
    Serial.println(" deg/s");

    Serial.print("Z: ");
    Serial.print(data.gyroZ, 2);
    Serial.println(" deg/s");

    // ALERT
    Serial.println();

    if (data.possibleFaint == 1) {

      Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!");
      Serial.println("!!! POSSIBLE FAINT !!!");
      Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!");

    } else {

      Serial.println("STATUS: NORMAL");
    }

    Serial.println("================================");
  }
}
