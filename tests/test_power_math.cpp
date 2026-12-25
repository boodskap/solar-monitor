// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <random>
#include "../firmware/solar_monitor/power_math.h"
#include "../firmware/solar_monitor/sensor_link.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static bool near(double a, double b, double by) { return std::fabs(a - b) <= by; }

constexpr double kPi = 3.14159265358979;
static std::mt19937 rng(1);

// The current of a load, in amperes: a plain wave, or the narrow pulses of a cheap power supply.
struct Load {
  double amps;
  bool pulses;
  double hz;
  double at(double t) const {
    const double wave = std::sin(2 * kPi * hz * t);
    if (!pulses) return amps * std::sqrt(2.0) * wave;
    const double size = std::fabs(wave) > 0.8 ? (std::fabs(wave) - 0.8) * 5 : 0;
    return amps * 3.05 * (wave < 0 ? -size : size);
  }
  double rms() const {
    double sum = 0;
    for (int i = 0; i < 20000; i++) sum += at(i / 20000.0 / hz) * at(i / 20000.0 / hz);
    return std::sqrt(sum / 20000);
  }
};

// What the firmware would read through a 30 A clamp and the ADS1115. A sample is started 512
// times a second, a little late at times, and is the mean over the 1/speed seconds that it takes.
static double readThrough(const Load& load, double speed, double stepVolts, double startAt) {
  power::Rms rms;
  std::normal_distribution<double> noise(0, 12e-6), late(0, 40e-6);
  for (int i = 0; i < 51; i++) {
    const double t = startAt + i / 512.0 + std::fabs(late(rng));
    double mean = 0;
    for (int k = 0; k < 16; k++) mean += load.at(t + (k + 0.5) / 16 / speed) / 16;
    const double volts = mean / 30 + 0.0003 + noise(rng);
    rms.add(static_cast<int32_t>(std::lround(volts / stepVolts)));
  }
  return power::clampMilliamps(rms.value(), stepVolts, 30, 0.0015f) / 1000;
}

// A week on a roof, seen through a clamp every 20 seconds and reported every 15 minutes. sun is 1
// for a clear sky. The inverter draws idleW of current at night, which the clamp takes for power.
struct Week {
  double worstToday = 0, worstDull = 0;  // share that "today" is off, on good days and on dull ones
  int days = 0, alarms = 0, madeAtNight = 0;
};
static Week liveThrough(double peakW, const double sun[7], double idleW, double cutFrom, double cutHours) {
  Week result;
  power::Made made = {};
  power::DayCounter counter(made, 20 * 3600);
  std::uniform_real_distribution<double> cloud(0.4, 1);
  uint64_t before = 0;
  for (int d = 0; d < 7; d++) {
    double truth = 0;
    for (int slot = 0; slot < 96; slot++) {
      uint64_t more = 0;
      const double shade = cloud(rng);
      for (int look = 0; look < 45; look++) {
        const double hour = slot / 4.0 + look / 180.0;
        double watts = 0;
        if (hour > 6.25 && hour < 18) watts = peakW * sun[d] * shade * std::pow(std::sin(kPi * (hour - 6.25) / 11.75), 1.3);
        if (hour >= cutFrom && hour < cutFrom + cutHours) watts = 0;
        const double seen = std::fmax(watts, idleW);
        truth += watts * 20 / 3.6e6;
        if (seen >= 100) more += power::microjoules(static_cast<float>(seen), 20000);
      }
      counter.update(more, power::deciwatts(more, 900000), 900000, 100, 360);
      if (slot > 80 && made.total != before) result.madeAtNight++;
      before = made.total;
      if (counter.nothingMade()) result.alarms++;
    }
    if (truth > 0.5) {
      result.days++;
      double& worst = sun[d] > 0.5 ? result.worstToday : result.worstDull;
      worst = std::fmax(worst, std::fabs(power::wattHours(made.today) / 1000.0 / truth - 1));
    }
  }
  return result;
}

int main() {
  const double fine = 0.256 / 32768, wide = 2.048 / 32768;

  // One look at a clamp may be a few percent off, but thousands of looks a day even that out.
  std::uniform_real_distribution<double> phase(0, 0.02), hz(49.5, 50.5), speed(774, 946);  // the converter's clock is only good to 10%
  for (const bool pulses : {false, true}) {
    double worst = 0, sum = 0;
    const int looks = 4000;
    for (int i = 0; i < looks; i++) {
      const bool big = i % 2;
      const Load load = {big ? 8.0 : 0.5, pulses, hz(rng)};
      const double off = readThrough(load, speed(rng), big ? wide : fine, phase(rng)) / load.rms() - 1;
      worst = std::fmax(worst, std::fabs(off));
      sum += off;
    }
    std::printf("%s: %.2f%% off on average, one look at most %.1f%%\n", pulses ? "Narrow pulses" : "Plain wave", sum / looks * 100, worst * 100);
    CHECK(std::fabs(sum / looks) < (pulses ? 0.05 : 0.005));
    CHECK(worst < (pulses ? 0.15 : 0.03));
  }
  CHECK(readThrough({0, false, 50}, 860, fine, 0) == 0);  // nothing on: exactly nothing

  power::Rms steady;
  for (int i = 0; i < 100; i++) steady.add(-1234);
  CHECK(steady.value() == 0);
  CHECK(steady.peak() == 1234);
  CHECK(power::Rms().value() == 0);

  CHECK(near(power::estimatedWatts(10000, 230, 100), 2300, 0.01));
  CHECK(near(power::estimatedWatts(10000, 230, 80), 1840, 0.01));

  // Energy: 2000 W for a day in 10 s steps is 48 kWh, to the last step.
  uint64_t day = 0;
  for (int i = 0; i < 8640; i++) day += power::microjoules(2000, 10000);
  CHECK(power::wattHours(day) == 48000);
  CHECK(power::deciwatts(day, 86400000) == 20000);
  CHECK(power::deciwatts(day, 0) == 0);
  CHECK(power::wattHours(power::pulsesToMicrojoules(3200, 3200)) == 1000);
  CHECK(power::wattHours(power::pulsesToMicrojoules(32000000, 3200)) == 10000000);  // 10000 kWh
  CHECK(power::pulsesToMicrojoules(5, 0) == 0);

  // Power from flashes: 1125 J each at 3200 per kWh, so one a second is 1125 W.
  power::PulsePower p;
  CHECK(p.update({0, 0, 0}, 1000, 1024, 3200) == 0);
  CHECK(near(p.update({61, 5000, 5000 + 60 * 1024}, 5000 + 60 * 1024 + 100, 1024, 3200), 11250, 1));
  CHECK(near(p.update({62, 5000, 5000 + 70 * 1024}, 5000 + 70 * 1024 + 100, 1024, 3200), 1125, 1));  // ten seconds for one
  CHECK(near(p.update({62, 5000, 5000 + 70 * 1024}, 5000 + 170 * 1024, 1024, 3200), 112, 1));        // and then quiet
  CHECK(near(p.update({62, 5000, 5000 + 70 * 1024}, 5000 + 71 * 1024, 1024, 3200), 112, 1));         // never rises without a flash
  power::PulsePower single;
  CHECK(single.update({1, 77, 77}, 1077, 1024, 3200) == 0);  // one flash tells nothing yet
  power::PulsePower wraps;
  wraps.update({1, 0xFFFFFC00u, 0xFFFFFC00u}, 0xFFFFFC10u, 1024, 3200);
  CHECK(near(wraps.update({2, 0xFFFFFC00u, 0}, 5, 1024, 3200), 11250, 1));  // the tick counter starts again

  // One day's energy, without a clock
  const double fine7[7] = {1, 0.9, 1, 0.3, 0.15, 0.8, 1}, broken[7] = {1, 1, 0, 0, 1, 1, 1};
  const Week clear = liveThrough(3000, fine7, 60, 0, 0);
  std::printf("A week at 3 kW: today is at most %.1f%% off on good days, %.1f%% on dull ones\n", clear.worstToday * 100, clear.worstDull * 100);
  // What is lost is the time below the threshold of 100 W, which matters more on a dull day.
  CHECK(clear.days == 7 && clear.worstToday < 0.01 && clear.worstDull < 0.08 && clear.alarms == 0 && clear.madeAtNight == 0);
  // With the best hours gone, a dull day of 1 kWh is mostly near the threshold.
  const Week cut = liveThrough(3000, fine7, 60, 10, 4);  // four hours without mains every day
  std::printf("With 4 hours without mains each day: %.1f%% and %.1f%%\n", cut.worstToday * 100, cut.worstDull * 100);
  CHECK(cut.days == 7 && cut.worstToday < 0.02 && cut.worstDull < 0.2 && cut.alarms == 0);
  const Week dead = liveThrough(3000, broken, 60, 0, 0);  // the inverter stands still for two days
  CHECK(dead.days == 5 && dead.worstToday < 0.01 && dead.alarms > 96);

  power::Made m = {};
  power::DayCounter c(m, 20 * 3600);
  const uint64_t kwh = power::kMicrojoulesPerKwh;
  c.update(kwh, 20000, 900000, 100, 360);
  c.update(1000, 50, 900000, 100, 360);  // a few flashes at night count in the total only
  CHECK(m.total == kwh + 1000 && m.today == kwh && m.quietMs == 900000);
  for (int i = 0; i < 22; i++) c.update(0, 0, 900000, 100, 360);  // 5 h 45 min: a long power cut
  c.update(kwh, 20000, 900000, 100, 360);
  CHECK(m.today == 2 * kwh);
  for (int i = 0; i < 24; i++) c.update(0, 0, 900000, 100, 360);  // 6 h: the night
  CHECK(m.today == 2 * kwh);  // still there to look at
  c.update(kwh, 20000, 900000, 100, 360);
  CHECK(m.today == kwh && m.total == 3 * kwh + 1000);
  c.update(0, 0, 4000000000u, 100, 360);  // must not run over
  CHECK(c.nothingMade() && m.today == 0);
  c.update(0, 0, 4000000000u, 100, 360);
  CHECK(c.nothingMade());
  c.update(kwh, 20000, 900000, 100, 360);
  CHECK(!c.nothingMade() && m.today == kwh);
  c.update(0, 0, 60000, 0, 360);  // a threshold of 0 does not take nothing for something
  CHECK(m.quietMs == 60000);

  // The longest report still fits, with its settings
  sensorlink::Report full, back;
  full.nodeId = 1;
  const uint8_t codes[] = {sensorlink::kPower, sensorlink::kEnergy, sensorlink::kEnergyToday, sensorlink::kAlarm, sensorlink::kSensorFault,
                           sensorlink::kPower, sensorlink::kPower, sensorlink::kPower, sensorlink::kTemperature};
  for (const uint8_t code : codes) CHECK(full.values.add(code, 99999999));
  for (int i = 0; i < 8; i++) CHECK(full.settings.add(18 + i, 100000));
  const uint8_t key[16] = {};
  uint8_t bytes[sensorlink::kMaxReportSize];
  const size_t size = sensorlink::encode(full, key, bytes);
  CHECK(size > 0 && sensorlink::decode(bytes, size, key, back) && back.values.count == 9 && back.settings.count == 8);

  std::printf(failures ? "%d checks failed\n" : "Solar arithmetic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
