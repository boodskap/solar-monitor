// Rooftop solar monitor: Seeed XIAO nRF52840 + Wio-SX1262, with a light sensor on the solar
// generation meter's LED, or a clamp around each phase of the inverter's AC output. Sleeping,
// radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
//
// A report carries, in this order:
//   power_w, energy_kwh, energy_today_kwh   what the panels make
//   alarm                                   nothing was made for longer than a night
//   sensor_fault                            there is nothing to measure with
//   power_2_w, power_3_w, power_4_w         clamp 1, 2 and 3, if they tell something more
//   temperature_c                           inside the housing
#include "sensor_node.h"

#include "clamps.h"
#include "meter_light.h"
#include "power_math.h"

struct SavedMade {
  uint32_t version;
  uint32_t check;
  power::Made made;
};
constexpr uint32_t MADE_VERSION = 1;
constexpr const char* MADE_FILE = "/made";
static_assert(sizeof(PRODUCT_SETTINGS) / sizeof(PRODUCT_SETTINGS[0]) <= sensorlink::kMaxSettings, "Too many settings");

power::Made made = {};
power::DayCounter day(made, NOTHING_MADE_S);
power::PulsePower pulsePower;
uint32_t pulsesCounted = 0;            // flashes that are already in made
uint64_t clampEnergy[3] = {};          // microjoules since the start, written by the clamp task
uint64_t clampAtReport[3] = {};
volatile bool clampsWork = false;
volatile bool saveBattery = false;
uint32_t reportedAt = 0, savedAt = 0;  // ticks
bool savedTonight = false;

constexpr int clampsFitted() { return (CLAMP_AMPS[0] > 0) + (CLAMP_AMPS[1] > 0) + (CLAMP_AMPS[2] > 0); }

uint32_t checkOf(const power::Made& m) {
  const uint8_t key[16] = {};  // only finds damage, so it needs no secret
  uint8_t bytes[20];
  memcpy(bytes, &m.total, 8);
  memcpy(bytes + 8, &m.today, 8);
  memcpy(bytes + 16, &m.quietMs, 4);
  return static_cast<uint32_t>(sensorlink::siphash24(key, bytes, sizeof(bytes)));
}

void saveMade() {
  SavedMade saved = {};
  saved.version = MADE_VERSION;
  saved.made = made;
  saved.check = checkOf(made);
  writeFile(MADE_FILE, &saved, sizeof(saved));
  savedAt = xTaskGetTickCount();
}

void loadMade() {
  SavedMade saved;
  if (readFile(MADE_FILE, &saved, sizeof(saved)) && saved.version == MADE_VERSION && saved.check == checkOf(saved.made)) made = saved.made;
}

// Runs beside the rest. Looks at the clamps every few seconds, and takes the power as steady
// from one look to the next.
void clampTask(void*) {
  uint32_t before = xTaskGetTickCount();
  while (true) {
    float milliamps[3];
    const bool good = clamps::read(milliamps);
    const uint32_t now = xTaskGetTickCount();
    const uint32_t ms = static_cast<uint32_t>(static_cast<uint64_t>(now - before) * 1000 / configTICK_RATE_HZ);
    before = now;
    if (good) {
      const uint8_t factors[3] = {sensorlink::kClamp1Percent, sensorlink::kClamp2Percent, sensorlink::kClamp3Percent};
      float watts[3], sum = 0;
      for (int i = 0; i < 3; i++) sum += watts[i] = power::estimatedWatts(milliamps[i], setting(sensorlink::kMainsVolts), setting(factors[i]));
      // At night the clamps feel the inverter's own current, which is not made by the sun.
      if (sum >= setting(sensorlink::kThreshold)) {
        uint64_t more[3];
        for (int i = 0; i < 3; i++) more[i] = power::microjoules(watts[i], ms);
        taskENTER_CRITICAL();
        for (int i = 0; i < 3; i++) clampEnergy[i] += more[i];
        taskEXIT_CRITICAL();
      }
    }
    clampsWork = good;
    vTaskDelay((saveBattery ? CLAMP_EVERY_LOW_S : CLAMP_EVERY_S) * configTICK_RATE_HZ);
  }
}

void prepareSensor() { pinMode(clamps::PIN_SDA_ADC, INPUT); }

// Brings made up to now, and gives the power since the last time in steps of 0.1 W.
int32_t takeStock(int32_t clampPower[3]) {
  const power::Pulses pulses = meterlight::read();
  const uint32_t now = xTaskGetTickCount();
  const uint32_t ms = static_cast<uint32_t>(static_cast<uint64_t>(now - reportedAt) * 1000 / configTICK_RATE_HZ);
  reportedAt = now;

  uint64_t clamped = 0;
  for (int i = 0; i < 3; i++) {
    taskENTER_CRITICAL();
    const uint64_t energy = clampEnergy[i];
    taskEXIT_CRITICAL();
    clampPower[i] = power::deciwatts(energy - clampAtReport[i], ms);
    clamped += energy - clampAtReport[i];
    clampAtReport[i] = energy;
  }
  const int32_t perKwh = setting(sensorlink::kPulsesPerKwh);
  const int32_t metered = pulsePower.update(pulses, now, configTICK_RATE_HZ, perKwh);
  const uint64_t flashed = power::pulsesToMicrojoules(pulses.count - pulsesCounted, perKwh);
  pulsesCounted = pulses.count;

  const int32_t made10 = perKwh > 0 ? metered : power::deciwatts(clamped, ms);
  day.update(perKwh > 0 ? flashed : clamped, made10, ms, setting(sensorlink::kThreshold), setting(sensorlink::kQuietMinutes));
  return made10;
}

void beforeRestart() {
  int32_t clampPower[3];
  takeStock(clampPower);
  saveMade();
}

void measure(sensorlink::Report& report, float chipC) {
  int32_t clampPower[3];
  const int32_t made10 = takeStock(clampPower);
  const bool onMeter = setting(sensorlink::kPulsesPerKwh) > 0;
  const bool withClamps = clampsFitted() > 0 && clampsWork;
  const bool blind = !onMeter && !withClamps;

  // Readings of one kind are told apart by their order, so this order must stay.
  if (!blind) {
    report.values.add(sensorlink::kPower, made10);
    report.values.add(sensorlink::kEnergy, power::wattHours(made.total));
    report.values.add(sensorlink::kEnergyToday, power::wattHours(made.today));
    report.values.add(sensorlink::kAlarm, day.nothingMade());
  }
  report.values.add(sensorlink::kSensorFault, blind);
  // One clamp alone is the total already. Beside the meter's light, or on three phases, they say more.
  if (withClamps && (onMeter || clampsFitted() > 1)) {
    for (int i = 0; i < 3; i++) report.values.add(sensorlink::kPower, clampPower[i]);
  }
  report.values.add(sensorlink::kTemperature, lroundf(chipC * 10));

  // The evening is the best time to charge the pack, so everything is saved by then.
  const bool sunset = made.quietMs >= SAVE_AFTER_SUNSET_S * 1000;
  const bool low = report.batteryMv < BATTERY_SAVE_MV;
  const uint32_t since = xTaskGetTickCount() - savedAt;
  if ((low && !saveBattery) || (sunset && !savedTonight) || since >= (low ? SAVE_EVERY_LOW_S : SAVE_EVERY_S) * configTICK_RATE_HZ) saveMade();
  savedTonight = sunset;
  saveBattery = low;
}

void setup() {
  beginNode();
  loadMade();
  reportedAt = savedAt = xTaskGetTickCount();
  meterlight::begin();
  if (clampsFitted() > 0) {
    // Ahead of the main program, so that the radio cannot upset the timing of the samples
    xTaskCreate(clampTask, "clamps", 512, nullptr, TASK_PRIO_NORMAL, nullptr);
    delay(5000);  // let the clamps be read once, so that the first report knows whether they work
  }
}
void loop() { runNode(); }
