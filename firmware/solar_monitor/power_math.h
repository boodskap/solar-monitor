// Arithmetic of the solar monitor. It uses no Arduino code, so it can be tested on a computer.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace power {

// ---------- Clamps ----------

// Root mean square of samples, without their mean. The mean is only the small offset between
// the two inputs, and carries no current.
class Rms {
 public:
  void add(int32_t sample) {
    count_++;
    sum_ += sample;
    squares_ += static_cast<int64_t>(sample) * sample;
    const int32_t size = sample < 0 ? -sample : sample;
    if (size > peak_) peak_ = size;
  }
  uint32_t count() const { return count_; }
  int32_t peak() const { return peak_; }
  float value() const {
    if (count_ == 0) return 0;
    const double mean = static_cast<double>(sum_) / count_;
    const double variance = static_cast<double>(squares_) / count_ - mean * mean;
    return variance > 0 ? static_cast<float>(sqrt(variance)) : 0;
  }

 private:
  uint32_t count_ = 0;
  int64_t sum_ = 0, squares_ = 0;
  int32_t peak_ = 0;
};

// The ADS1115 averages over each sample of 1/860 s, which takes 0.55% off a 50 Hz wave.
constexpr float kAveragingGain = 1.0056f;

// rms in steps of the converter, stepVolts per step, for a clamp that gives 1 V at clampAmps.
// Less than smallestShare of clampAmps is noise and counts as nothing.
inline float clampMilliamps(float rms, float stepVolts, uint16_t clampAmps, float smallestShare) {
  const float volts = rms * stepVolts * kAveragingGain;
  return volts < smallestShare ? 0 : volts * clampAmps * 1000;
}

// Estimated real power. factorPercent is the power factor, or whatever makes it agree with a meter.
inline float estimatedWatts(float milliamps, int32_t mainsVolts, int32_t factorPercent) {
  return milliamps / 1000 * mainsVolts * factorPercent / 100;
}

// ---------- Energy ----------
// Counted in microjoules, so that nothing is lost by rounding. 64 bits hold 5 million kWh.

constexpr uint64_t kMicrojoulesPerKwh = 3600000000000ULL;

inline uint64_t microjoules(float watts, uint32_t ms) { return static_cast<uint64_t>(static_cast<double>(watts) * ms * 1000 + 0.5); }
inline uint64_t pulsesToMicrojoules(uint32_t pulses, uint32_t pulsesPerKwh) {
  return pulsesPerKwh ? kMicrojoulesPerKwh / pulsesPerKwh * pulses : 0;
}
// In steps of 0.001 kWh, as reports carry it
inline int32_t wattHours(uint64_t uj) { return static_cast<int32_t>(uj / (kMicrojoulesPerKwh / 1000)); }
// Mean power in steps of 0.1 W, as reports carry it
inline int32_t deciwatts(uint64_t uj, uint32_t ms) { return ms ? static_cast<int32_t>((uj / 100 + ms / 2) / ms) : 0; }

// ---------- The generation meter's flashes ----------

struct Pulses {
  uint32_t count;    // since power-up
  uint32_t firstAt;  // when the first one came, in ticks
  uint32_t lastAt;   // when the last one came
};

// Mean power from the time between flashes. That is far finer than counting them in a fixed time:
// at 100 W and 3200 flashes per kWh there are only 5 in a minute.
class PulsePower {
 public:
  // Returns steps of 0.1 W.
  int32_t update(const Pulses& now, uint32_t nowTicks, uint32_t ticksPerSecond, uint32_t pulsesPerKwh) {
    if (pulsesPerKwh == 0 || now.count == 0) return 0;
    const double perFlash = 3.6e7 * ticksPerSecond / pulsesPerKwh;  // 0.1 W times ticks
    // The very first flash only starts the clock.
    const uint32_t flashes = now.count - (count_ ? count_ : 1);
    const uint32_t ticks = now.lastAt - (count_ ? lastAt_ : now.firstAt);
    if (flashes > 0 && ticks > 0) power_ = static_cast<int32_t>(perFlash * flashes / ticks + 0.5);
    // Long without a flash: the power can be no more than one flash in that time.
    const uint32_t quiet = nowTicks - now.lastAt;
    if (quiet > 0 && perFlash / quiet < power_) power_ = static_cast<int32_t>(perFlash / quiet);
    count_ = now.count;
    lastAt_ = now.lastAt;
    return power_;
  }

 private:
  uint32_t count_ = 0, lastAt_ = 0;
  int32_t power_ = 0;
};

// ---------- One day's energy, without a clock ----------

// Kept through a restart
struct Made {
  uint64_t total;    // microjoules since the start
  uint64_t today;    // microjoules since the last night
  uint32_t quietMs;  // how long nothing has been made
};

// The sensor does not know the time. A long quiet stretch must have been the night, so the first
// power after it begins a new day. A cloud or a power cut is shorter and does not.
class DayCounter {
 public:
  DayCounter(Made& made, uint32_t nothingMadeS) : made_(made), nothingMadeMs_(nothingMadeS * 1000) {}

  // more was made in the last ms milliseconds, at a mean of power (steps of 0.1 W).
  void update(uint64_t more, int32_t power, uint32_t ms, int32_t thresholdW, int32_t quietMinutes) {
    made_.total += more;
    if (power > 0 && power >= thresholdW * 10) {
      if (made_.quietMs >= static_cast<uint32_t>(quietMinutes) * 60000) made_.today = 0;
      made_.today += more;
      made_.quietMs = 0;
      return;
    }
    made_.quietMs = ms < nothingMadeMs_ - made_.quietMs ? made_.quietMs + ms : nothingMadeMs_;
    if (nothingMade()) made_.today = 0;
  }
  // No sun, or no inverter, for longer than a night
  bool nothingMade() const { return made_.quietMs >= nothingMadeMs_; }

 private:
  Made& made_;
  uint32_t nothingMadeMs_;
};

}  // namespace power
