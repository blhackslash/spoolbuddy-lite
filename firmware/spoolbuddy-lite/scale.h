// Averaging, stability and calibration for the HX711's raw readings.
// No Arduino dependencies.
#pragma once

#include <math.h>
#include <stdint.h>

class Scale {
 public:
  void add(int32_t raw) {
    push(_raw, _rawCount, AVERAGE_OVER, (float)raw);
    float sum = 0;
    for (uint8_t i = 0; i < _rawCount; i++) sum += _raw[i];
    _average = sum / _rawCount;
    push(_averages, _averageCount, STABLE_OVER, _average);
    _samples++;
  }

  void setCalibration(int32_t tareOffset, float factor) {
    _tareOffset = tareOffset;
    _factor = factor;
  }

  // Makes the current load the new zero.
  void tare() { _tareOffset = averageRaw(); }

  // Bambuddy's default factor is 1: grams are then still raw counts.
  bool calibrated() const { return _factor != 1.0f && _factor != 0.0f; }

  // Whether the average stayed within 2 g for the last STABLE_OVER samples.
  bool stable() const {
    if (_averageCount < STABLE_OVER) return false;
    float low = _averages[0], high = _averages[0];
    for (uint8_t i = 1; i < _averageCount; i++) {
      low = fminf(low, _averages[i]);
      high = fmaxf(high, _averages[i]);
    }
    float spread = high - low;
    return calibrated() ? spread * fabsf(_factor) < STABLE_GRAMS : spread < STABLE_COUNTS;
  }

  bool hasReading() const { return _rawCount > 0; }
  int32_t averageRaw() const { return (int32_t)lroundf(_average); }
  float grams() const { return (_average - _tareOffset) * _factor; }
  int32_t tareOffset() const { return _tareOffset; }
  float factor() const { return _factor; }
  uint32_t samples() const { return _samples; }

  // Samples after which nothing measured before them is left in the result.
  static constexpr uint8_t SETTLE_SAMPLES = 8 + 10;

 private:
  static constexpr uint8_t AVERAGE_OVER = 8;  // the HX711 gives 10 samples/s
  static constexpr uint8_t STABLE_OVER = 10;
  static constexpr float STABLE_GRAMS = 2.0f;
  static constexpr float STABLE_COUNTS = 900.0f;  // about 2 g on a 5 kg cell

  static void push(float* values, uint8_t& count, uint8_t capacity, float value) {
    if (count == capacity) {
      for (uint8_t i = 1; i < capacity; i++) values[i - 1] = values[i];
      count--;
    }
    values[count++] = value;
  }

  float _raw[AVERAGE_OVER] = {};
  float _averages[STABLE_OVER] = {};
  uint8_t _rawCount = 0;
  uint8_t _averageCount = 0;
  float _average = 0;
  int32_t _tareOffset = 0;
  float _factor = 1.0f;
  uint32_t _samples = 0;
};
