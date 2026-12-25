// The current clamps, one for each phase of the inverter, on an ADS1115 converter at D6 (SDA) and D7 (SCL).
// Inputs A0 to A2 are the clamps and A3 is the half-voltage point that they all share.
#pragma once
#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "power_math.h"

namespace clamps {

constexpr uint8_t PIN_SDA_ADC = D6, PIN_SCL_ADC = D7;
constexpr uint8_t ADDRESS = 0x48;  // ADDR pin to GND, or left open on boards that have a resistor there
constexpr uint8_t REG_RESULT = 0, REG_CONFIG = 1;
constexpr uint16_t ONE_FAST_SAMPLE = 0x81E3;  // start one, at 860 a second, and then sleep
constexpr TickType_t TICKS_PER_SAMPLE = 2;     // 512 samples a second
constexpr int SAMPLES = configTICK_RATE_HZ / 10 / TICKS_PER_SAMPLE;  // five waves of 50 Hz

struct Range {
  uint16_t bits;
  float stepVolts;
};
constexpr Range FINE = {0x0A00, 0.256f / 32768};  // up to 0.18 V, 5.4 A on a 30 A clamp
constexpr Range WIDE = {0x0400, 2.048f / 32768};

inline bool startSample(uint8_t clamp, const Range& range) {
  const uint16_t config = ONE_FAST_SAMPLE | (clamp + 1) << 12 | range.bits;
  Wire.beginTransmission(ADDRESS);
  Wire.write(REG_CONFIG);
  Wire.write(static_cast<uint8_t>(config >> 8));
  Wire.write(static_cast<uint8_t>(config));
  return Wire.endTransmission() == 0;
}

inline bool takeSample(int16_t& sample) {
  Wire.beginTransmission(ADDRESS);
  Wire.write(REG_RESULT);
  if (Wire.endTransmission() != 0 || Wire.requestFrom(ADDRESS, static_cast<size_t>(2)) != 2) return false;
  const uint8_t high = Wire.read();
  sample = static_cast<int16_t>(high << 8 | static_cast<uint8_t>(Wire.read()));
  return true;
}

// Reads one clamp. Every sample is started on the clock's tick: left to run by itself, the
// converter keeps its own time, which is up to 10% off and could fall into step with the mains.
// Returns false if the converter does not answer.
inline bool readRange(uint8_t clamp, const Range& range, power::Rms& rms) {
  TickType_t wake = xTaskGetTickCount();
  vTaskDelayUntil(&wake, 1);
  if (!startSample(clamp, range)) return false;
  for (int i = 0; i < SAMPLES; i++) {
    vTaskDelayUntil(&wake, TICKS_PER_SAMPLE);
    int16_t sample;
    if (!takeSample(sample) || !startSample(clamp, range)) return false;
    rms.add(sample);
  }
  return true;
}

// Current in milliamperes through each clamp, 0 for one that is not there.
inline bool read(float milliamps[3]) {
  Wire.setPins(PIN_SDA_ADC, PIN_SCL_ADC);
  Wire.begin();
  Wire.setClock(400000);
  bool good = true;
  for (uint8_t i = 0; i < 3 && good; i++) {
    milliamps[i] = 0;
    if (CLAMP_AMPS[i] == 0) continue;
    const Range* range = &FINE;
    power::Rms rms;
    good = readRange(i, *range, rms);
    if (good && rms.peak() > 32000) {  // too much for the fine range
      range = &WIDE;
      rms = power::Rms();
      good = readRange(i, *range, rms);
    }
    milliamps[i] = power::clampMilliamps(rms.value(), range->stepVolts, CLAMP_AMPS[i], CLAMP_SMALLEST_SHARE);
  }
  Wire.end();
  return good;
}

}  // namespace clamps
