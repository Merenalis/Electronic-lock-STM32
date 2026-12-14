#include "app.hpp"
#include <string.h>

void App::init() {
  state_time = timer->get_millis();
  DoorState door_state = door_sensor->get_state();
  if (door_state == DoorState::CLOSED) {
    state = LockState::WAITING_FOR_PIN;
    close_lock();
    lcd->set_cursor(1, 0);
    lcd->lcd_print("Door: CLOSED");
  } else {
    state = LockState::DOOR_OPEN;
    lcd->clear();
    lcd->set_cursor(1, 0);
    lcd->lcd_print("Door: OPEN");
  }
}

void App::handle_state(LockState new_state) {
  if (state == new_state)
    return;
  state = new_state;
  state_time = timer->get_millis();

  switch (state) {
  case LockState::WAITING_FOR_PIN:
    if (door_sensor->get_state() == DoorState::CLOSED) {
      close_lock();
    }
    break;
  case LockState::ACCESS_GRANTED:
    open_lock();
    failed_attempts = 0;

    break;
  case LockState::ACCESS_DENIED:
    lcd->clear();
    lcd->lcd_print("Access denied");
    break;
  case LockState::DOOR_OPEN:
    lcd->set_cursor(1, 0);
    lcd->lcd_print("Door: OPEN");

    break;
  case LockState::LOCKED_OUT:
    lcd->clear();
    lcd->lcd_print("Too many attempts");

    break;
  default:
    break;
  }
}

void App::update() {
  switch (state) {
  case LockState::WAITING_FOR_PIN:
    break;

  case LockState::ACCESS_GRANTED:
    if (door_sensor->get_state() == DoorState::OPEN) {
      handle_state(LockState::DOOR_OPEN);
    } else if (timer->get_millis() - state_time >= unlock_duration) {
      handle_state(LockState::WAITING_FOR_PIN);
    }
    break;

  case LockState::ACCESS_DENIED:
    if (timer->get_millis() - state_time >= denied_duration) {
      handle_state(LockState::WAITING_FOR_PIN);
    }
    break;
  case LockState::DOOR_OPEN:
    if (door_sensor->get_state() == DoorState::CLOSED) {
      handle_state(LockState::CLOSING_DELAY);
    }
    break;

  case LockState::CLOSING_DELAY:
    if (door_sensor->get_state() == DoorState::OPEN) {
      handle_state(LockState::DOOR_OPEN);
    } else if (timer->get_millis() - state_time >= closing_delay) {
      handle_state(LockState::WAITING_FOR_PIN);
    }
    break;

  case LockState::LOCKED_OUT:
    if (timer->get_millis() - state_time >= lockout_duration) {
      failed_attempts = 0;
      handle_state(LockState::WAITING_FOR_PIN);
    }
  }
}

void App::open_lock() {
  servo->set_angle(180);
  lcd->clear();
  lcd->lcd_print("ACCESS GRANTED");
}

void App::close_lock() {
  servo->set_angle(0);
  lcd->clear();
  lcd->lcd_print("Enter pin:");
}

void App::handle_key(char key) {
  if (state != LockState::WAITING_FOR_PIN) {
    return;
  }
  PinEntry::Result result = pin_entry.handle_key(key);

  switch (result) {
  case PinEntry::Result::Submitted: {
    if (pin_entry.matches(storage->get_pin())) {
      handle_state(LockState::ACCESS_GRANTED);
    } else {
      failed_attempts++;

      if (failed_attempts == 5) {
        handle_state(LockState::LOCKED_OUT);
      } else {
        handle_state(LockState::ACCESS_DENIED);
      }
    }

    pin_entry.clear();
    break;
  }
  case PinEntry::Result::Changed: {
    uint8_t length = pin_entry.get_length();

    lcd->set_cursor(0, 10 + length);
    lcd->lcd_print(&pin_entry.data()[length - 1]);
    break;
  }
  case PinEntry::Result::Cancelled: {
    lcd->clear();
    lcd->lcd_print("Enter pin:");
    break;
  }
  default:
    break;
  }
}
