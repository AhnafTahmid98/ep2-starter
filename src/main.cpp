// Chosen axis: Z. LED turns ON when Z > 4.0 m/s².
// Observed readings: UP = +8.0, SIDEWAYS = -2.4, DOWN = -12.4 m/s².
// Surprising: The sensor showed 8.0 instead of 9.8 m/s² when flat.
// Tested Z-axis threshold: above +4.0 m/s² enables the LED

/*
 * Embedded Programming 2 — Session 1: your first flash
 * --------------------------------------------------------------------------
 * The smallest thing that proves the WHOLE chain works:
 *   your code -> compiler -> USB -> real silicon -> and back to your screen.
 *
 * About the LED: this board has no ordinary on/off LED. It carries a single
 * addressable RGB LED (a WS2812), so you don't switch it on — you send it a
 * colour. neopixelWrite(pin, red, green, blue) does that for you.
 *
 * Check the silkscreen next to the LED for its pin! Ours says "RGB@IO38".
 * Other ESP32-S3 boards put it on GPIO48 — if yours does, change the line
 * below. (This is why LED_BUILTIN doesn't help here: it assumes GPIO48.)
 *
 * The serial "hello" is the guaranteed proof: if you see it in the monitor,
 * your toolchain, your cable and your board are all fine.
 *
 * SCOPE_PIN is for the PicoScope block later in the session: a plain 1 kHz
 * square wave, always running, that you can find on the scope in seconds.
 * It is deliberately NOT the LED pin — see the note above ledcSetup().
 */


#if 0

#include <Arduino.h>

#define RGB_LED_PIN 38   // silkscreen: RGB@IO38
#define SCOPE_PIN    2   // J3 pin 5, four pins down from GND — probe this one

void setup() {
  Serial.begin(115200);
  delay(300);                                 // let serial come up before printing
  Serial.println();
  Serial.println("Hello from ESP32-S3 — the whole chain works!");

  /*
   * A test signal for the oscilloscope.
   *
   * Why a separate pin, when the LED is already blinking? Because the LED is
   * a WS2812: its pin sits idle-low and carries a ~30 us burst of pulses only
   * at the instant the colour changes. Twice a second, for 30 microseconds —
   * that is 0.006 % of the time. Finding that on a scope is a genuinely hard
   * first capture. GPIO2 gives you an easy one: a steady square wave that is
   * always there.
   *
   * LEDC is the ESP32's hardware PWM. Once set up it runs on its own, so the
   * delay(500) calls in loop() below don't disturb it at all.
   */


  ledcSetup(0, 1000, 10);        // channel 0, 1 kHz, 10-bit duty resolution
  ledcAttachPin(SCOPE_PIN, 0);
  ledcWrite(0, 512);             // 512 / 1023 = 50 % duty -> a square wave
  Serial.println("Scope test signal: 1 kHz square wave on GPIO2");
}

void loop() {
  neopixelWrite(RGB_LED_PIN, 0, 24, 0);       // dim green (r, g, b)
  Serial.println("blink: on");
  delay(500);

  neopixelWrite(RGB_LED_PIN, 0, 0, 0);        // off
  Serial.println("blink: off");
  delay(500);
}



#include <Arduino.h>

#define LED_PIN 40

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_PIN, OUTPUT);

  Serial.println();
  Serial.println("Plain LED blinking on GPIO40.");
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  Serial.println("LED ON");
  delay(500);

  digitalWrite(LED_PIN, LOW);
  Serial.println("LED OFF");
  delay(500);
}



#include <Arduino.h>

#define LED_PIN 40

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_PIN, OUTPUT);

  Serial.println("My blink pattern");
}

void loop() {
  // First quick blink test successful
  digitalWrite(LED_PIN, HIGH);
  delay(200);

  digitalWrite(LED_PIN, LOW);
  delay(200);

  // Second quick blink successful
  digitalWrite(LED_PIN, HIGH);
  delay(200);

  digitalWrite(LED_PIN, LOW);

  // Longer pause
  delay(2500);
}



/*
 * Session 2 — I2C bus scanner.
 * --------------------------------------------------------------------------
 * The first tool for any I2C sensor: ask every address, see who answers.
 * Copy this into src/main.cpp, then build + upload.
 *
 * Expected:
 *   I2C device found at 0x68
 *
 * If nothing is found:
 *   - check SDA/SCL wiring
 *   - check 3V3 power
 *   - check GND
 */

#include <Arduino.h>
#include <Wire.h>

#define SDA_PIN 8
#define SCL_PIN 9

void setup() {
  Serial.begin(115200);
  delay(300);

  Wire.begin(SDA_PIN, SCL_PIN);

  Serial.println();
  Serial.println("Scanning the I2C bus...");

  int found = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);

    if (Wire.endTransmission() == 0) {
      Serial.printf("I2C device found at 0x%02X\n", addr);
      found++;
    }
  }

  if (found > 0) {
    Serial.println("Done.");
  } else {
    Serial.println("Nothing found - check wiring, power, and GND.");
  }
}

void loop() {
}



#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  delay(300);

  Wire.begin(8, 9);   // SDA = GPIO8, SCL = GPIO9

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found - run the I2C scanner.");
    while (true) {
      delay(1000);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  Wire.beginTransmission(0x68);
  Wire.write(0x1C);
  Wire.endTransmission(false);

  Wire.requestFrom(0x68, 1);

  if (Wire.available()) {
    uint8_t config = Wire.read();

    Serial.printf("ACCEL_CONFIG: 0x%02X\n", config);
    Serial.printf("Range bits: %u\n", (config >> 3) & 0x03);
  }
}

void loop() {
  sensors_event_t a, g, t;

  mpu.getEvent(&a, &g, &t);

  Wire.beginTransmission(0x68);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  if (Wire.requestFrom(0x68, 6) == 6) {
    int16_t rawX = (Wire.read() << 8) | Wire.read();
    int16_t rawY = (Wire.read() << 8) | Wire.read();
    int16_t rawZ = (Wire.read() << 8) | Wire.read();

    Serial.printf(
        "RAW: X=%d Y=%d Z=%d | Z converted=%.2f m/s²\n",
        rawX, rawY, rawZ,
        rawZ / 16384.0 * 9.80665
    );
  }

  Serial.printf("%.2f,%.2f,%.2f\n",
                a.acceleration.x,
                a.acceleration.y,
                a.acceleration.z);

  delay(20);
}

// End of previous exercises

/*
 * Embedded Programming 2 — Session 02
 * Exercise: Potentiometer ADC Reading
 *
 * Previous exercises are preserved above.
 *
 * Wiring:
 * Pot outer leg 1 -> 3V3
 * Pot outer leg 2 -> GND
 * Pot middle leg  -> GPIO4
 */

#include <Arduino.h>

#define POT_PIN 4

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("Potentiometer — turn the knob.");
}

void loop() {
  int raw = analogRead(POT_PIN);  // 0 .. 4095
  Serial.println(raw);
  delay(100);
}



/*
 * Embedded Programming 2 — Session 02
 * Exercise: Potentiometer controls LED brightness
 *
 * Wiring:
 * Potentiometer:
 *   Outer leg 1 -> 3V3
 *   Middle leg  -> GPIO4
 *   Outer leg 2 -> GND
 *
 * External LED:
 *   GPIO40 -> 220-330 ohm resistor -> LED (+)
 *   LED (-) -> GND
 */

#include <Arduino.h>

#define POT_PIN 4
#define LED_PIN 40

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(LED_PIN, OUTPUT);
  Serial.println();
  Serial.println("Knob dims LED — turn the knob.");
}

void loop() {
  int raw  = analogRead(POT_PIN);         // 0 .. 4095
  int duty = raw / 16;                    // 0 .. 255
  if (duty > 255) duty = 255;

  analogWrite(LED_PIN, duty);

  Serial.printf("raw %4d -> duty %3d\n", raw, duty);
  delay(50);
}


/*
 * Embedded Programming 2 — Session 02
 * Exercise: I2C ACK/NACK Debugging
 *
 * Test sequence:
 * 0x68 -> ACK
 * 0x69 -> NACK
 * 0x68 -> ACK
 *
 * Wiring:
 * SDA -> GPIO8
 * SCL -> GPIO9
 * VCC -> 3V3
 * GND -> GND
 */

#include <Arduino.h>
#include <Wire.h>

constexpr uint8_t REQUEST_ADDRESS = 0x68;

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(8, 9);
  Wire.setClock(100000);
}

void loop() {
  Wire.beginTransmission(REQUEST_ADDRESS);
  uint8_t status = Wire.endTransmission();

  Serial.printf("Address 0x%02X: Wire status %u\n",
                REQUEST_ADDRESS, status);

  // Status 0: acknowledged
  // Status 2: address not acknowledged

  delay(1000);
}


/*
 * Embedded Programming 2 — Session 02
 * Exercise: MPU-6050 Motion Recording
 *
 * Current exercise:
 * Record wave, shake and idle datasets.
 *
 * Wiring:
 * MPU-6050 VCC -> 3V3
 * MPU-6050 GND -> GND
 * MPU-6050 SDA -> GPIO8
 * MPU-6050 SCL -> GPIO9
 */

#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(8, 9);

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found — run the I2C scanner first.");
    while (true) delay(1000);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
}

void loop() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  Serial.printf("%.2f,%.2f,%.2f\n",
                a.acceleration.x,
                a.acceleration.y,
                a.acceleration.z);

  delay(20);
}

#endif  // End of previous exercises


/*
 * Embedded Programming 2 — Session 02
 * FINAL HOMEWORK: Tilt switches, knob dims
 *
 * MPU-6050:
 *   VCC -> 3V3
 *   GND -> GND
 *   SDA -> GPIO8
 *   SCL -> GPIO9
 *
 * Potentiometer:
 *   Outer pins -> 3V3 and GND
 *   Middle pin -> GPIO4
 *
 * External LED:
 *   GPIO40 -> 220-330 ohm resistor -> LED (+)
 *   LED (-) -> GND
 */

#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

#define POT_PIN 4
#define LED_PIN 40

// Preliminary threshold based on our MPU-6050 tests
const float TILT_THRESHOLD = 4.0;

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);

  Wire.begin(8, 9);

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found.");
    while (true) {
      delay(1000);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);

  Serial.println("Tilt switches, knob dims");
}

void loop() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  // Read Z-axis acceleration
  float z = a.acceleration.z;

  // Read potentiometer
  int raw = analogRead(POT_PIN);
  int duty = raw / 16;

  if (duty > 255) duty = 255;

  // Orientation controls LED enable
  bool ledEnabled = (z > TILT_THRESHOLD);

  if (ledEnabled) {
    analogWrite(LED_PIN, duty);
  } else {
    analogWrite(LED_PIN, 0);
  }

  Serial.printf(
      "Z: %.2f | Pot: %d | Duty: %d | LED: %s\n",
      z,
      raw,
      ledEnabled ? duty : 0,
      ledEnabled ? "ON" : "OFF"
  );

  delay(50);
}
