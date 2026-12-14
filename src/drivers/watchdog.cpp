#include "watchdog.hpp"
#include "stm32f103xb.h"

void Watchdog::init() {
  IWDG->KR = Watchdog::IWDG_KEY_ENABLE;

  while (IWDG->SR & IWDG_SR_PVU) {
  }
  IWDG->PR = IWDG_PR_PR_0 | IWDG_PR_PR_1;

  while (IWDG->SR & IWDG_SR_RVU) {
  }
  IWDG->RLR = 2499;
  IWDG->KR = Watchdog::IWDG_KEY_RELOAD;
  IWDG->KR = Watchdog::IWDG_KEY_START;
}

void Watchdog::feed() { IWDG->KR = Watchdog::IWDG_KEY_RELOAD; }