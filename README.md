# Electronic Door Lock (STM32F103)

A keypad-controlled electronic door lock written in **bare-metal C++** (CMSIS, no HAL) for the **STM32F103C8T6 "Blue Pill"**. The lock opens a servo-driven bolt after a correct PIN, knows whether the door is physically open or closed, stores the PIN in internal Flash so it survives power loss, and recovers from firmware hangs with a watchdog.

> All peripheral drivers (GPIO, Timer, I2C, LCD, Servo, Flash, Watchdog) are written from scratch at register level. The goal of the project is to learn and demonstrate embedded fundamentals: non-blocking design, debouncing, state machines, safe Flash storage, and fault recovery.

<!-- TODO: add a photo of the assembled device and/or a short demo GIF -->

<!-- !\[Demo](docs/demo.gif) -->

\---

## Features

* **4x4 matrix keypad** with non-blocking scanning and debounce; one event per key press (holding a key does not repeat).
* **PIN entry** with on-screen feedback on a 16x2 I2C LCD; `\*` cancels, `#` confirms.
* **Servo-driven bolt** that opens on a correct PIN and closes again automatically.
* **Door sensor (reed switch)** that tells the lock whether the door is open or closed.
The bolt is **only closed when the door is closed**, so it can never be driven into an open door.
* **Persistent PIN in internal Flash** with a magic number, format version and CRC-16. A corrupted or missing record falls back to a default PIN instead of bricking the lock.
* **Independent watchdog (IWDG)** that resets the MCU if the main loop ever hangs.
* **Fully non-blocking main loop**: no `delay()` in the application logic; all timing is based on a 1 ms hardware timer tick.

\---

## Hardware

|Part|Notes|
|-|-|
|MCU board|STM32F103C8T6 "Blue Pill"|
|Keypad|4x4 matrix membrane keypad (8 wires)|
|Display|16x2 character LCD with I2C backpack (HD44780 + PCF8574)|
|Actuator|Servo SG90, angle 0° = locked, 180° = unlocked|
|Door sensor|Two-wire magnetic reed switch (closed contact = magnet near = door closed)|
|Power|USB|

### Pinout

|Function|Pin|Notes|
|-|-|-|
|Door sensor|`PA0`|Input with internal pull-up, other wire to GND|
|Keypad rows|`PB8`–`PB11`|Open-drain outputs|
|Keypad columns|`PB12`–`PB15`|Inputs with internal pull-up|
|LCD (I2C)|`PB6` (SCL), `PB7` (SDA)|Default pins (no remap), open-drain, pull-ups on the LCD backpack|
|Servo (PWM)|`PA8`|TIM1, 0° = locked, 180° = unlocked, powered from 5 V|
|Test LED|`PC13`|On-board LED, active low (used during development)|

\---

### Lock state machine

```mermaid
stateDiagram-v2
    \[\*] --> WAITING\_FOR\_PIN: door closed at start
    \[\*] --> DOOR\_OPEN: door open at start
    WAITING\_FOR\_PIN --> ACCESS\_GRANTED: correct PIN
    WAITING\_FOR\_PIN --> ACCESS\_DENIED: wrong PIN
    ACCESS\_DENIED --> WAITING\_FOR\_PIN: timeout
    ACCESS\_GRANTED --> DOOR\_OPEN: door opened
    ACCESS\_GRANTED --> WAITING\_FOR\_PIN: unlock timeout, door still closed
    DOOR\_OPEN --> CLOSING\_DELAY: door closed
    CLOSING\_DELAY --> DOOR\_OPEN: door opened again
    CLOSING\_DELAY --> WAITING\_FOR\_PIN: delay elapsed, bolt closes
```

`App::update()` decides **when** to change state (it polls the door sensor and timers every loop iteration). `App::handle\_state()` performs the **entry actions** of the new state (move the servo, update the LCD, record the entry time).

The bolt is closed only when the door sensor reports `CLOSED`. This is checked both in the transitions and as a second line of defense inside the entry action.

\---

## Key design decisions

### Non-blocking everything

Every module exposes an `update()` that is called from the main loop and compares `get\_millis()` against a stored timestamp. Time differences are always computed as `now - start`, which stays correct across the 32-bit millisecond counter overflow.

### Debouncing (door sensor and keypad)

A mechanical contact "rings" for a few milliseconds when it changes. A new value is only accepted after the raw reading has stayed unchanged for a debounce time (default 30 ms):

1. read the raw level and compare it with the previous raw level;
2. if it changed, remember it and restart the timer;
3. if it has been stable for the debounce time and differs from the confirmed state, accept it.

The keypad uses the same scheme, with "which key is pressed" as the raw value, and scans the matrix only every few milliseconds.

### Keypad matrix scanning

Rows are configured as **open-drain** outputs and columns as inputs with pull-ups. To scan, one row at a time is pulled low, columns are read after a short settling time, and the row is released. Open-drain rows mean two simultaneous key presses can never short two driven outputs together.

### Safe startup (no bolt movement on an open door)

After a reset the pull-up on the door sensor pin needs a moment to settle, so the first reading can be wrong. The door sensor is therefore given time to produce a stable value before `App::init()` decides whether to lock the bolt. If the door is open at start, the bolt is **not** driven closed.

This bug was found by testing: unlock, open the door, press the reset button, and the bolt used to close on the open door.

### Persistent PIN in Flash

The PIN is stored in the last 1 KB page of internal Flash.

Record layout (16 bytes, no padding, checked with `static\_assert`):

* **`FlashDriver`** knows only registers: unlock/lock, page erase, half-word programming, status flags, bounded waits and read-back verification. It refuses to touch addresses outside the data page.
* **`Storage`** knows the record format. `load()` checks magic, version, length and CRC; `save()` builds the record, erases the page, writes it and verifies it by loading it back.
* If the record is missing or corrupted, the lock falls back to the default PIN instead of becoming unusable.

Tested scenarios: empty Flash, save then reset, and a deliberately corrupted byte (CRC mismatch is detected and the default PIN is used).

### Watchdog

The independent watchdog (IWDG, clocked from the internal LSI oscillator) is started **after** all initialization is complete and is fed in **one place only**: at the end of the main loop. Because it is not fed from interrupts or from individual modules, a hang anywhere in the loop leads to a reset.

* Prescaler 32, reload value 2499, a timeout of roughly 2s (LSI is imprecise, 30–60 kHz).
* The timeout is deliberately much longer than a Flash page erase.
* The debugger freeze bit for IWDG is set so breakpoints do not reset the MCU.

\---

## Usage

1. Power the board. The LCD shows `Enter pin:`.
2. Type the PIN. Digits appear on the display.
3. `#` confirms, `\*` cancels the current input.
4. Correct PIN: the bolt opens and the LCD shows `ACCESS GRANTED`. Wrong PIN: `Access denied`.
5. Open the door. The lock waits and does **not** move the bolt while the door is open.
6. Close the door. After a short delay the bolt closes and the lock returns to `Enter pin:`.

\---

## Roadmap

* \[ ] Change PIN from the keypad (authorize with the current PIN first)
* \[ ] Hashed PIN
* \[ ] Event log in Flash
* \[ ] RFID (RC522)





