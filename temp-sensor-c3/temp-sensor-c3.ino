#include <Arduino.h>
#include <math.h>

// --- PIN DEFINITIONS (ESP32-C3 SuperMini) ---
const int THERMISTOR_PIN = 1;  // GPIO 1 (Junction between 10k resistor & 10k thermistor)
const int FAN_PIN        = 4;  // GPIO 4 (PWM signal to AOD4184 module)

// --- TEMPERATURE & SPEED SETTINGS ---
const float TEMP_START = 40.0; // Turn fan ON when S20+ reaches 40°C
const float TEMP_STOP  = 36.0; // Turn fan OFF once cooled back to 36°C
const float TEMP_MAX   = 55.0; // Hit 100% fan speed at 55°C

const int PWM_MIN = 115;       // Minimum quiet speed (0-255); raise if fan buzzes/stalls
const int PWM_MAX = 255;       // Full speed

// --- 10K NTC THERMISTOR SETTINGS ---
const float SERIES_RESISTOR    = 10000.0; // 10k fixed resistor (3V3 to GPIO 1)
const float NOMINAL_RESISTANCE = 10000.0; // 10k thermistor @ 25°C (GPIO 1 to GND)
const float NOMINAL_TEMP       = 25.0;
const float B_COEFFICIENT      = 3950.0;  // Change to 3435.0 if room temp reads off

bool fanRunning = false;

float readTemperatureC() {
  // Average 10 samples to eliminate ADC noise
  uint32_t totalMv = 0;
  for (int i = 0; i < 10; i++) {
    totalMv += analogReadMilliVolts(THERMISTOR_PIN);
    delay(5);
  }
  float mv = totalMv / 10.0;

  // Safety fallback: if thermistor disconnects or shorts, run fan at 100%
  if (mv <= 20.0 || mv >= 3280.0) {
    return 99.0;
  }

  float v = mv / 1000.0;
  float resistance = SERIES_RESISTOR * (v / (3.3 - v));

  float steinhart = log(resistance / NOMINAL_RESISTANCE) / B_COEFFICIENT;
  steinhart += 1.0 / (NOMINAL_TEMP + 273.15);
  return (1.0 / steinhart) - 273.15;
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
  analogWriteFrequency(FAN_PIN, 250); // 250 Hz works smoothly with 2-wire brushless fans
  analogWrite(FAN_PIN, 0);
}

void loop() {
  float tempC = readTemperatureC();
  int targetPWM = 0;

  if (!fanRunning && tempC >= TEMP_START) {
    fanRunning = true;
    // Brief 400ms full-power kick so the brushless fan spins up reliably before slowing down
    analogWrite(FAN_PIN, 255);
    delay(400);
  } else if (fanRunning && tempC <= TEMP_STOP) {
    fanRunning = false;
  }

  if (fanRunning) {
    if (tempC >= TEMP_MAX) {
      targetPWM = PWM_MAX;
    } else {
      // Smoothly scale speed between TEMP_START and TEMP_MAX
      targetPWM = map((int)(tempC * 10), (int)(TEMP_START * 10), (int)(TEMP_MAX * 10), PWM_MIN, PWM_MAX);
      targetPWM = constrain(targetPWM, PWM_MIN, PWM_MAX);
    }
  } else {
    targetPWM = 0;
  }

  analogWrite(FAN_PIN, targetPWM);

  Serial.print("S20+ Temp: ");
  Serial.print(tempC, 1);
  Serial.print(" C | Fan PWM: ");
  Serial.println(targetPWM);

  delay(1500);
}
