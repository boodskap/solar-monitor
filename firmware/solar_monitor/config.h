// Settings built into this sensor. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from sensor to sensor (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB. Eight is the most there can be.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kSolarProduct;
constexpr const char* PRODUCT_NAME = "Rooftop solar";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 900},
    // Printed on the solar generation meter, as "imp/kWh". 0: there is no light sensor on that
    // meter, and the clamps give the numbers.
    {sensorlink::kPulsesPerKwh, 3200},
    {sensorlink::kMainsVolts, 230},
    // A clamp feels current only. These say how much of it is real power, one for each phase.
    {sensorlink::kClamp1Percent, 98},
    {sensorlink::kClamp2Percent, 98},
    {sensorlink::kClamp3Percent, 98},
    // Watts. Less than this counts as making nothing: an inverter draws some current at night.
    {sensorlink::kThreshold, 100},
    // A new day begins with the first sun after this many minutes of making nothing. It has to be
    // longer than any power cut in the day, and shorter than the night.
    {sensorlink::kQuietMinutes, 360},
};

// The clamps on the inverter's output, one for each phase: the current that gives 1 V, which is
// printed on them, or 0 for one that is not there. Only clamps that give a voltage (built-in
// resistor) fit this circuit. A three-phase inverter needs all three.
constexpr uint16_t CLAMP_AMPS[3] = {30, 0, 0};
constexpr uint32_t CLAMP_EVERY_S = 20;          // how often the clamps are looked at
constexpr uint32_t CLAMP_EVERY_LOW_S = 60;      // the same with a low battery
constexpr float CLAMP_SMALLEST_SHARE = 0.0015f; // less than this share of CLAMP_AMPS counts as 0

constexpr uint32_t PULSE_SHORTEST_MS = 25;      // flashes closer together than this are flicker
constexpr uint32_t AIM_LIGHT_S = 180;           // after a start, the green light copies the meter's
// How often the kWh go to the flash. Taking the battery pack out loses what came after the last
// time. They are also saved once in the evening, after the sun has gone.
constexpr uint32_t SAVE_EVERY_S = 4 * 3600;
constexpr uint32_t SAVE_AFTER_SUNSET_S = 3600;
constexpr uint32_t SAVE_EVERY_LOW_S = 3600;     // with a low battery, when the pack is about to go

// After this long without any power, something is wrong: no night is that long in India. The
// alarm goes on, and "today" goes back to 0.
constexpr uint32_t NOTHING_MADE_S = 20 * 3600;

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop reporting and wait for a charged pack
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
