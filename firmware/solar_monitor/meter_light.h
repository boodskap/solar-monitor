// Counts the flashes of the solar generation meter's LED. A phototransistor pulls D0 down when it is
// lit. The chip's low-power comparator watches D0 while everything else sleeps.
// The pull-up is 220 k, so the XIAO's D0 pin must be cut off from the radio board, which has 10 k there.
#pragma once
#include <Arduino.h>

#include "config.h"
#include "power_math.h"

namespace meterlight {

static volatile uint32_t count = 0, firstAt = 0, lastAt = 0;
static volatile uint32_t aimUntil = 0;

inline void begin() {
  // D0 is P0.02, which is analog input 0. The trip point is half the supply, with hysteresis.
  NRF_LPCOMP->PSEL = LPCOMP_PSEL_PSEL_AnalogInput0;
  NRF_LPCOMP->REFSEL = LPCOMP_REFSEL_REFSEL_Ref4_8Vdd;
  NRF_LPCOMP->HYST = LPCOMP_HYST_HYST_Enabled;
  NRF_LPCOMP->ENABLE = LPCOMP_ENABLE_ENABLE_Enabled << LPCOMP_ENABLE_ENABLE_Pos;
  NRF_LPCOMP->EVENTS_READY = 0;
  NRF_LPCOMP->TASKS_START = 1;
  while (!NRF_LPCOMP->EVENTS_READY) {}
  NRF_LPCOMP->EVENTS_DOWN = 0;
  NRF_LPCOMP->EVENTS_UP = 0;
  NRF_LPCOMP->INTENSET = LPCOMP_INTENSET_DOWN_Msk | LPCOMP_INTENSET_UP_Msk;
  aimUntil = xTaskGetTickCount() + AIM_LIGHT_S * configTICK_RATE_HZ;
  NVIC_SetPriority(COMP_LPCOMP_IRQn, 6);
  NVIC_ClearPendingIRQ(COMP_LPCOMP_IRQn);
  NVIC_EnableIRQ(COMP_LPCOMP_IRQn);
}

inline power::Pulses read() {
  taskENTER_CRITICAL();
  const power::Pulses now = {count, firstAt, lastAt};
  taskEXIT_CRITICAL();
  return now;
}

}  // namespace meterlight

extern "C" void COMP_LPCOMP_IRQHandler(void) {
  using namespace meterlight;
  const uint32_t now = xTaskGetTickCountFromISR();
  const bool aiming = static_cast<int32_t>(aimUntil - now) > 0;
  if (NRF_LPCOMP->EVENTS_DOWN) {  // lit
    NRF_LPCOMP->EVENTS_DOWN = 0;
    if (count == 0 || now - lastAt >= PULSE_SHORTEST_MS * configTICK_RATE_HZ / 1000) {
      if (count == 0) firstAt = now;
      lastAt = now;
      count = count + 1;
    }
    if (aiming) digitalWrite(LED_GREEN, LOW);  // on
  }
  if (NRF_LPCOMP->EVENTS_UP) {  // dark
    NRF_LPCOMP->EVENTS_UP = 0;
    digitalWrite(LED_GREEN, HIGH);  // off
  }
  (void)NRF_LPCOMP->EVENTS_UP;  // make sure the events are cleared before leaving
}
