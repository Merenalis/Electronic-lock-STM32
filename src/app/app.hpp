#include "../drivers/door_sensor.hpp"
#include "../drivers/lcd.hpp"
#include "../drivers/pin_entry.hpp"
#include "../drivers/servo.hpp"
#include "../drivers/storage.hpp"
#include "../drivers/timer.hpp"

enum class LockState {
  WAITING_FOR_PIN,
  ACCESS_GRANTED,
  ACCESS_DENIED,
  DOOR_OPEN,
  CLOSING_DELAY,
  LOCKED_OUT
};

class App {
public:
  App(Timer &timer, Servo &servo, LCD &lcd, DoorSensor &door_sensor,
      Storage &storage)
      : timer(&timer), servo(&servo), lcd(&lcd), door_sensor(&door_sensor),
        storage(&storage) {}

  void init();
  void handle_state(LockState new_state);
  void update();
  void open_lock();
  void close_lock();
  bool checkPassword();
  void handle_key(char key);

private:
  Timer *timer;
  Servo *servo;
  LCD *lcd;
  DoorSensor *door_sensor;
  Storage *storage;
  LockState state;
  PinEntry pin_entry;
  uint32_t unlock_time = 0;
  uint32_t state_time = 0;
  uint8_t failed_attempts = 0;

  static constexpr uint8_t failed_attempts_to_lock = 5;
  static constexpr uint32_t lockout_duration = 30000;
  static constexpr uint32_t unlock_duration = 5000;
  static constexpr uint32_t denied_duration = 5000;
  static constexpr uint32_t closing_delay = 2000;
};