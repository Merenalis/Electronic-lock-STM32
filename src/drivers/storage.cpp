#include "storage.hpp"
#include "flash_driver.hpp"
#include <string.h>

constexpr uint16_t Storage::MAGIC;
constexpr uint16_t Storage::VERSION;
constexpr uint16_t Storage::MAX_PIN_LEN;

void Storage::init() {
  memcpy(pin_, "1234", 5);
  pin_length_ = 4;

  LoadStatus s = load();
  // Ok: pin_ уже перезаписано з Flash
  // NoData/Corrupted: лишається "1234"
}

uint16_t Storage::crc16(const uint8_t *data, uint16_t length) {
  uint16_t crc = 0xFFFFu;

  for (uint16_t i = 0; i < length; ++i) {
    crc ^= static_cast<uint16_t>(data[i]);

    for (uint8_t bit = 0; bit < 8u; ++bit) {
      if ((crc & 0x0001u) != 0u) {
        crc = static_cast<uint16_t>((crc >> 1) ^ 0xA001u);
      } else {
        crc = static_cast<uint16_t>(crc >> 1);
      }
    }
  }

  return crc;
}

Storage::LoadStatus Storage::load() {
  uint8_t raw[sizeof(Record)];
  for (uint32_t i = 0; i < sizeof(Record); i += 2) {
    uint16_t word = flash_->read_half_word(FlashDriver::DATA_START + i);
    raw[i] = word & 0xFF;   // молодший байт
    raw[i + 1] = word >> 8; // старший байт
  }

  Record rec;
  memcpy(&rec, raw, sizeof(Record));

  // 1) Це взагалі наші дані? Порожня Flash дасть 0xFFFF.
  if (rec.magic != MAGIC) {
    return LoadStatus::NoData;
  }

  // 2) Чи знаємо ми цю версію формату?
  if (rec.version != VERSION) {
    return LoadStatus::NoData;
  }

  // 3) Чи довжина розумна? Захист від виходу за буфер.
  if (rec.length == 0 || rec.length > MAX_PIN_LEN) {
    return LoadStatus::Corrupted;
  }

  // 4) Чи збігається контрольна сума?
  uint16_t calc = crc16(raw, sizeof(Record) - sizeof(uint16_t));
  if (calc != rec.crc) {
    return LoadStatus::Corrupted;
  }

  memcpy(pin_, rec.pin, rec.length);
  pin_[rec.length] = '\0';
  pin_length_ = static_cast<uint8_t>(rec.length);
  return LoadStatus::Ok;
}

Storage::SaveStatus Storage::save(const char *pin, uint8_t length) {
  if (pin == nullptr || length == 0 || length > Storage::MAX_PIN_LEN) {
    return Storage::SaveStatus::InvalidPin;
  }
  for (uint8_t i = 0; i < length; ++i) {
    if (pin[i] < '0' || pin[i] > '9') {
      return Storage::SaveStatus::InvalidPin;
    }
  }

  Record rec;
  memset(&rec, 0, sizeof(rec)); // усе нулями, зокрема "хвіст" pin і crc

  rec.magic = MAGIC;
  rec.version = VERSION;
  rec.length = length;
  memcpy(rec.pin, pin, length); // решта pin лишається нулями

  const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&rec);
  rec.crc = crc16(bytes, sizeof(Record) - sizeof(uint16_t));

  FlashStatus st = flash_->erase_page(FlashDriver::DATA_START);
  if (st != FlashStatus::Ok) {
    return SaveStatus::FlashError;
  }

  st = flash_->write(FlashDriver::DATA_START, bytes, sizeof(Record));
  if (st != FlashStatus::Ok) {
    return SaveStatus::FlashError;
  }

  LoadStatus ls = load();
  if (ls != LoadStatus::Ok || length != pin_length_ ||
      memcmp(pin_, pin, length) != 0) {
    return SaveStatus::VerifyFailed;
  }
  return SaveStatus::Ok;
}
