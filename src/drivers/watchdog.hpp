#include "stm32f103xb.h"

class Watchdog {
public:
  void init();
  void feed();

private:
  static constexpr uint32_t IWDG_KEY_START = 0xCCCC;
  static constexpr uint32_t IWDG_KEY_RELOAD = 0xAAAA;
  static constexpr uint32_t IWDG_KEY_ENABLE = 0x5555;
};