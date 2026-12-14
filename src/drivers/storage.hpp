#pragma once
#include "flash_driver.hpp"
#include "stm32f1xx.h"

class Storage {
public:
  Storage(FlashDriver &flash) : flash_(&flash) {}
  static constexpr uint16_t MAX_PIN_LEN = 4U;
  enum class LoadStatus { Ok = 0, NoData = 1, Corrupted = 2, FlashError = 3 };
  enum class SaveStatus { Ok, InvalidPin, FlashError, VerifyFailed };

  void init();
  const char *get_pin() const { return pin_; }
  uint8_t get_length() const { return pin_length_; }
  SaveStatus save(const char *pin, uint8_t length);

private:
  FlashDriver *flash_;
  static constexpr uint16_t MAGIC = 0xA55AU;
  static constexpr uint16_t VERSION = 1U;
  struct Record {
    uint16_t magic;
    uint16_t version;
    uint16_t length;
    char pin[MAX_PIN_LEN];
    uint16_t crc;
  };

  char pin_[MAX_PIN_LEN + 1] = {};
  uint8_t pin_length_ = 0;
  static uint16_t crc16(const uint8_t *data, uint16_t length);
  LoadStatus load();
};