#include "flash_driver.hpp"
#include "stm32f103xb.h"
#include "stm32f1xx.h"

uint16_t FlashDriver::read_half_word(uint32_t address) {
  return *reinterpret_cast<const volatile uint16_t *>(address);
}

FlashStatus FlashDriver::erase_page(uint32_t address) {
  if (!is_valid_address(address)) {
    return FlashStatus::InvalidAddress;
  }

  FlashStatus status = wait_ready(10000000);

  if (status != FlashStatus::Ok) {
    return status;
  }
  status = unlock();

  if (status != FlashStatus::Ok) {
    return status;
  }

  FLASH->CR |= FLASH_CR_PER;
  FLASH->AR = address;
  FLASH->CR |= FLASH_CR_STRT;

  status = wait_ready(10000000);

  status = check_status();
  if (status != FlashStatus::Ok)
    return status;

  FLASH->CR &= ~FLASH_CR_PER;
  lock();

  if (status != FlashStatus::Ok) {
    return status;
  }

  for (uint32_t offset = 0; offset < PAGE_SIZE; offset += 2) {
    if (read_half_word(address + offset) != 0xFFFF) {
      return FlashStatus::VerifyFailed;
    }
  }

  return FlashStatus::Ok;
}

FlashStatus FlashDriver::wait_ready(uint32_t max_iterations) {
  while (FLASH->SR & FLASH_SR_BSY) {
    if (max_iterations-- == 0) {
      return FlashStatus::Timeout;
    }
  }

  return FlashStatus::Ok;
}

FlashStatus FlashDriver::unlock() {
  if (FLASH->CR & FLASH_CR_LOCK) {
    FLASH->KEYR = FLASH_KEY1;
    FLASH->KEYR = FLASH_KEY2;
  }

  if (FLASH->CR & FLASH_CR_LOCK) {
    return FlashStatus::LockFailed;
  }

  return FlashStatus::Ok;
}

void FlashDriver::lock() { FLASH->CR |= FLASH_CR_LOCK; }

bool FlashDriver::is_valid_address(uint32_t address) {
  return address >= DATA_START && address < DATA_END &&
         (address - FLASH_START) % PAGE_SIZE == 0;
}

bool FlashDriver::is_valid_write_address(uint32_t address) {
  return address >= DATA_START && address + 2 <= DATA_END && address % 2 == 0;
}

FlashStatus FlashDriver::check_status() {
  uint32_t status = FLASH->SR;
  FlashStatus result = FlashStatus::Ok;

  if (status & FLASH_SR_WRPRTERR) {
    result = FlashStatus::WriteProtected;
  } else if (status & FLASH_SR_PGERR) {
    result = FlashStatus::ProgramError;
  }
  clear_flags();

  return result;
}

void FlashDriver::clear_flags() {
  FLASH->SR = (FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR);
}

FlashStatus FlashDriver::write_half_word(uint32_t address, uint16_t value) {
  uint16_t current = read_half_word(address);

  if (!is_valid_write_address(address)) {
    return FlashStatus::InvalidAddress;
  }
  if (value == current) {
    return FlashStatus::Ok;
  }
  if (current != 0xFFFF) {
    return FlashStatus::NotErased;
  }
  FlashStatus status = wait_ready(10000000);

  if (status != FlashStatus::Ok) {
    return status;
  }

  // main
  status = unlock();

  if (status != FlashStatus::Ok) {
    return status;
  }
  clear_flags();
  FLASH->CR |= FLASH_CR_PG;
  volatile uint16_t *flash_ptr = reinterpret_cast<volatile uint16_t *>(address);
  *flash_ptr = value;
  status = wait_ready(10000000);
  FlashStatus result_status = check_status();

  FLASH->CR &= ~FLASH_CR_PG;
  lock();

  if (value != read_half_word(address)) {
    return FlashStatus::VerifyFailed;
  }

  if (status != FlashStatus::Ok) {
    return status;
  }

  if (result_status != FlashStatus::Ok) {
    return result_status;
  }

  return FlashStatus::Ok;
}

FlashStatus FlashDriver::write(uint32_t address, const uint8_t *data,
                               uint32_t length) {

  if (data == nullptr || length == 0 || length % 2 != 0)
    return FlashStatus::InvalidArgument;

  if (!is_valid_write_address(address) || (address + length > DATA_END)) {
    return FlashStatus::InvalidAddress;
  }

  for (uint32_t offset = 0; offset < length; offset += 2) {
    if (read_half_word(address + offset) != 0xFFFF) {
      return FlashStatus::NotErased;
    }
  }

  for (uint32_t offset = 0; offset < length; offset += 2) {
    uint16_t low = data[offset];
    uint16_t high = data[offset + 1];
    uint16_t value = (low | (high << 8));

    FlashStatus status = write_half_word(address + offset, value);

    if (status != FlashStatus::Ok) {
      return status;
    }
  }

  return FlashStatus::Ok;
}