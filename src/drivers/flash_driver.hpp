#pragma once
#include "stm32f1xx.h"

enum class FlashStatus {
  Ok,
  Busy,
  Timeout,
  WriteProtected,
  ProgramError,
  InvalidAddress,
  VerifyFailed,
  LockFailed,
  NotErased,
  InvalidArgument
};

class FlashDriver {
public:
  FlashDriver() {};
  uint16_t read_half_word(uint32_t address);
  FlashStatus erase_page(uint32_t address);
  FlashStatus write(uint32_t address, const uint8_t *data, uint32_t length);
  static constexpr uint32_t DATA_START = 0x0800F800;

private:
  static constexpr uint32_t FLASH_START = 0x08000000;
  static constexpr uint32_t FLASH_END = 0x08010000;
  static constexpr uint32_t PAGE_SIZE = 1024;

  // Приклад: останні 2 КБ під дані
  static constexpr uint32_t DATA_END = 0x08010000;

  FlashStatus wait_ready(uint32_t max_iterations);
  FlashStatus unlock();
  void lock();
  bool is_valid_address(uint32_t address);
  bool is_valid_write_address(uint32_t address);
  FlashStatus check_status();
  void clear_flags();
  FlashStatus write_half_word(uint32_t address, uint16_t value);
};