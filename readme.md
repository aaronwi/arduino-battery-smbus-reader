This was a little project I made to read the battery health status and other info about used medical lithium iron phosphate battery (LiFePO4) batteries using an Arduino and the SMBus.

Making it public with some minor updates to error checking.

I used it with the orange 40Ah U1LiFe Inventus Power and ICCNexergy LifeP04 batteries, but should work with any of theirs that have the RJ-45 jack and probably any others that use SMBus. Pinouts below.


# Smart Battery SMBus Reader (Arduino)

Read health and status data from SMBus-compliant smart battery packs — including **Inventus Power** and **ICCNexergy** brands — using an Arduino and a standard RJ-45 Ethernet cable.

---

## Overview

Smart battery packs (used in medical devices, UPS systems, and industrial equipment) communicate over **SMBus**, which is electrically and protocol-compatible with I²C. This project uses an Arduino Uno (or ATtiny85) to poll the battery's built-in gas gauge IC via SMBus and report health metrics over USB serial.

The physical connection uses a **standard Cat5/Cat6 Ethernet cable with RJ-45 connectors** as a convenient multi-conductor cable — it is **not** used as a network connection.

---

## Hardware

### RJ-45 Pinout (Inventus Power U1LiFe™)

| Pin | Signal       | Notes                          |
|-----|--------------|--------------------------------|
| 1   | GND          | Common ground                  |
| 2   | Reserved     | Do not connect                 |
| 3   | Reserved     | Do not connect                 |
| 4   | Reserved     | Do not connect                 |
| 5   | Reserved     | Do not connect                 |
| 6   | SCL          | I²C/SMBus clock                |
| 7   | SDA          | I²C/SMBus data                 |
| 8   | 5V Reserved  | Do not connect (see note below)|

> **Pin 8 (5V Reserved):** Do not connect. The Arduino provides its own regulated 5V; connecting battery-sourced power risks damage.

### Pull-up Resistors — Required

SMBus/I²C are **open-drain** buses. Both SCL and SDA **must** be pulled high to VCC through resistors. Without them the bus will not function.

**Recommended values:**

| Bus Speed       | Pull-up Resistor |
|-----------------|------------------|
| SMBus (standard, ≤100 kHz) | **4.7 kΩ** |
| Fast-mode I²C (400 kHz)    | **2.2 kΩ** |

This code uses `I2C_SLOWMODE 2`, which targets roughly 25 kHz — **4.7 kΩ** pull-ups to 5V are correct for this configuration.

Connect one 4.7 kΩ resistor between SCL (RJ-45 pin 6) and 5V, and another between SDA (RJ-45 pin 7) and 5V.

### Arduino Uno Wiring

| Arduino Pin | Connects To         |
|-------------|---------------------|
| A4 (SDA)    | RJ-45 Pin 7 (SDA)   |
| A5 (SCL)    | RJ-45 Pin 6 (SCL)   |
| GND         | RJ-45 Pin 1 (GND)   |
| 5V          | Pull-up resistors   |

> **Note:** Do **not** connect Arduino 5V directly to the battery's RJ-45 Pin 8.

### ATtiny85 Wiring (Alternative)

| ATtiny85 Pin | Connects To         |
|--------------|---------------------|
| PB0 (SDA)    | RJ-45 Pin 7 (SDA)   |
| PB2 (SCL)    | RJ-45 Pin 6 (SCL)   |
| GND          | RJ-45 Pin 1 (GND)   |

Uncomment the ATtiny85 `#define` block in the sketch and comment out the Uno block.

---

## Software Dependencies

Install via the Arduino Library Manager or manually:

- [SoftI2CMaster](https://github.com/felias-fogg/SoftI2CMaster) — bit-banged I²C, required for SMBus slow-mode timing
- `SPI.h` — included with the Arduino IDE (used by `SoftI2CMaster` internally)

---

## Installation

1. Clone or download this repository.
2. Install the `SoftI2CMaster` library.
3. Open the `.ino` sketch in the Arduino IDE.
4. Select your board (**Tools → Board → Arduino Uno**).
5. Select the correct COM port.
6. Upload the sketch.
7. Open **Serial Monitor** at **9600 baud**.

---

## Usage

After uploading, the sketch polls the battery every 10 seconds and prints a report to the serial monitor, including:

- Manufacturer name, device name, chemistry
- Serial number and manufacture date
- Design capacity, full charge capacity, remaining capacity
- Relative and absolute state of charge (%)
- Voltage, current, temperature
- Cycle count, state of health
- Individual cell voltages (cells 1–4)
- Charging current/voltage limits

---

## Supported Battery Commands (SMBus Register Map)

| Register Name          | Address | Type   |
|------------------------|---------|--------|
| Battery Mode           | 0x03    | Word   |
| Temperature            | 0x08    | Word   |
| Voltage                | 0x09    | Word   |
| Current                | 0x0A    | Word   |
| Relative SOC           | 0x0D    | Word   |
| Absolute SOC           | 0x0E    | Word   |
| Remaining Capacity     | 0x0F    | Word   |
| Full Charge Capacity   | 0x10    | Word   |
| Time to Full           | 0x13    | Word   |
| Charging Current       | 0x14    | Word   |
| Charging Voltage       | 0x15    | Word   |
| Battery Status         | 0x16    | Word   |
| Cycle Count            | 0x17    | Word   |
| Design Capacity        | 0x18    | Word   |
| Design Voltage         | 0x19    | Word   |
| Manufacture Date       | 0x1B    | Word   |
| Serial Number          | 0x1C    | Word   |
| Manufacturer Name      | 0x20    | String |
| Device Name            | 0x21    | String |
| Cell Chemistry         | 0x22    | String |
| Manufacturer Data      | 0x23    | String |
| State of Health        | 0x54    | Word   |
| Cell 1–8 Voltages      | 0x3C–0x43 | Word |

> Individual cell voltages (0x3C–0x3F) are known **not to work** on some Lenovo and Dell packs. This is a battery firmware limitation, not a bug in this code.

---

## Known Issues and Code Notes

### `CELL4_VOLTAGE` and `MFG_DATA3C` share address `0x3C`
```cpp
#define CELL4_VOLTAGE  0x3C
#define MFG_DATA3C     0x3C   // ← same address!
```
These two defines share the same register address. `MFG_DATA3C` is never called in `loop()`, so there is no runtime conflict, but the duplicate is confusing. If you add calls to `MFG_DATA3C`, you will actually read Cell 4 voltage data. Consider removing or renaming the unused define to avoid future confusion.

### `CELL2_VOLTAGE`, `CELL3_VOLTAGE`, `CELL4_VOLTAGE` addresses are non-standard
The SBS specification places individual cell voltages at `0x3C`–`0x3F` (Cell 4 down to Cell 1, reversed). Many batteries do not implement these at all. Treat results from these registers as battery-specific and verify against your pack's datasheet.

### `i2c_init()` called twice in `setup()`
```cpp
Serial.println(i2c_init());  // first call — return value printed before Serial is ready
// ...
i2c_init();                  // second call
```
The first call happens before `while (!Serial)` — on boards that require USB enumeration (Leonardo, Micro, etc.) this print may be lost. On the Uno, it prints immediately but is an unnecessary duplicate. The `while (!Serial)` guard should be moved before both calls. On a standard Uno this is harmless, but it's worth cleaning up.

### `fetchWord()` returns `int`, not `uint16_t`
```cpp
int fetchWord(byte func) { ... }
```
SMBus word values are unsigned 16-bit. Returning a signed `int` means values above 32,767 (e.g., some raw temperature or capacity readings) will appear negative. Consider changing the return type to `uint16_t` — note that `CURRENT` is a legitimate signed value (negative = discharging), so that register should still be cast to `int16_t` at the call site.

### `CURRENT` sign handling
The Current register (`0x0A`) returns a signed value: positive = charging, negative = discharging. Because `fetchWord()` returns `int` and the cast `(int)b1|(((int)b2)<<8)` constructs the value with the sign bit in the high byte, this actually works correctly for current — but only incidentally. Making the signed/unsigned distinction explicit in the code would improve clarity.

### No I²C error checking
Neither `fetchWord()` nor `i2c_smbus_read_block()` check the return value of `i2c_start()` or `i2c_write()`. If the battery is disconnected or the address is wrong, the sketch will silently read garbage (typically `0xFF` bytes). Adding a check on `i2c_start()` return value and printing an error message would make failures obvious.

### `scan()` is commented out but functional
The `scan()` function is complete and useful for verifying connectivity. The standard SMBus battery address is `0x0B` (decimal 11). If you get no data, uncomment `scan()` in `setup()` to find the actual address your battery responds to.

### `deviceAddress` should be `const`
```cpp
byte deviceAddress = 11;
```
This value is never modified at runtime. Declaring it `const byte deviceAddress = 11;` communicates intent and prevents accidental modification.

### Magic number `11`
The comment says "standard I2C address for Smart Battery packs" but uses decimal `11` rather than the more readable hex `0x0B`. Both are correct; `0x0B` is conventional for SMBus battery documentation.

---

## Compatibility

| Battery Brand      | Tested | Notes                                      |
|--------------------|--------|--------------------------------------------|
| Inventus Power     | Yes    | U1LiFe™ and similar; use RJ-45 pinout above |
| ICCNexergy         | Yes    | Verify pinout against your model's datasheet |
| Dell laptop packs  | Partial | Cell voltages unavailable                  |
| Lenovo laptop packs| Partial | Cell voltages unavailable                  |
| Generic SBS packs  | Likely | Any SBS 1.1-compliant pack should work     |

---

## License

MIT — see `LICENSE` for details.

---

## References

- [Smart Battery Data Specification Rev 1.1](http://sbs-forum.org/specs/sbdat110.pdf) — SBS Forum
- [SoftI2CMaster library](https://github.com/felias-fogg/SoftI2CMaster)
- Inventus Power U1LiFe™ Battery User Guide (for RJ-45 pinout)
