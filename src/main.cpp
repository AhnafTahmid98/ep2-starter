/*
 * Session 4 — run YOUR trained model on the board.
 * --------------------------------------------------------------------------
 * PREREQUISITE (do this first, or it will NOT compile — that's expected):
 *   1. In Edge Impulse: Deployment -> "Arduino library" -> EON + int8 -> Build.
 *   2. Unzip the downloaded .zip into the lib/ folder of this project.
 *   3. Change the #include below to match the header the zip created
 *      (look in lib/<your-project>/  -> it ends in _inferencing.h).
 *
 * This is the honest shape of on-device ML:
 *   read the sensor -> fill a window -> run the model -> act on the result.
 * No web server, no network — just the sensor and the model.
 */
#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

// 👇 CHANGE THIS to your Edge Impulse project's header:
#include <EP2_Gesture_Recognition_inferencing.h>

Adafruit_MPU6050 mpu;

float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];   // the window — allocated once
int   i = 0;                                        // fill position

void act_on(ei_impulse_result_t &result) {
  // Pick the highest-confidence class.
  int   best = 0;
  float best_val = 0.0f;
  for (int k = 0; k < EI_CLASSIFIER_LABEL_COUNT; k++) {
    if (result.classification[k].value > best_val) {
      best_val = result.classification[k].value;
      best = k;
    }
  }
  // Your threshold is a DECISION, not a default. Pick it for the error that
  // hurts your project more (a missed event vs a false trigger).
  if (best_val > 0.60f) {
    Serial.printf(">> %s (%.0f%%)\n", result.classification[best].label, best_val * 100);
    // TODO: your action here — light the RGB LED, move a servo, send a message.
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(8, 9);
  if (!mpu.begin()) { Serial.println("MPU not found"); while (true) delay(1000); }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
}

void loop() {
  static uint32_t next_sample_us = micros();

  const uint32_t period_us =
      (uint32_t)(EI_CLASSIFIER_INTERVAL_MS * 1000.0f);

  while ((int32_t)(micros() - next_sample_us) < 0) {
    delayMicroseconds(100);
  }

  next_sample_us += period_us;

  static uint32_t window_start_ms = 0;

  if (i == 0) {
    window_start_ms = millis();
  }

  sensors_event_t a, g, t;

  mpu.getEvent(&a, &g, &t);
  buffer[i++] = a.acceleration.x;
  buffer[i++] = a.acceleration.y;
  buffer[i++] = a.acceleration.z;

  if (i >= EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
    uint32_t capture_ms = millis() - window_start_ms;

    Serial.printf("Window capture: %lu ms\n",
                  (unsigned long)capture_ms);

    signal_t signal;
    numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);

    ei_impulse_result_t result;

    uint32_t start = millis();

    EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);

    uint32_t inference_ms = millis() - start;

    if (err != EI_IMPULSE_OK) {
      Serial.printf("Classifier error: %d\n", (int)err);
    } else {
      Serial.printf("Inference time: %lu ms\n",
                    (unsigned long)inference_ms);
      act_on(result);
    }
    i = 0;
  }

}
