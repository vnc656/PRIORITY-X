# PRIORITY-X: Wiring guide (single junction, ESP32)

Use a breadboard. **Common ground everywhere** (ESP32 GND, every module GND, servo supply GND).

## 1. Master pin table

| Part | Part pin | ESP32 pin | Notes |
|---|---|---|---|
| **RC522** | SDA / SS | GPIO 5 | |
| | SCK | GPIO 18 | |
| | MOSI | GPIO 23 | |
| | MISO | GPIO 19 | |
| | RST | GPIO 27 | |
| | 3.3V | **3V3** | **Never 5V** |
| | GND | GND | |
| | IRQ | not connected | |
| **NS Red LED** | GPIO to 220 ohm to LED long leg (anode) | GPIO 13 | LED short leg (cathode) to GND |
| **NS Yellow LED** | same | GPIO 14 | |
| **NS Green LED** | same | GPIO 16 | |
| **EW Red LED** | same | GPIO 17 | |
| **EW Yellow LED** | same | GPIO 25 | |
| **EW Green LED** | same | GPIO 26 | |
| **LCD 16x2 I2C** | SDA | GPIO 21 | |
| | SCL | GPIO 22 | |
| | VCC | **VIN / 5V** pin | I2C backpack is usually 5V |
| | GND | GND | |
| **Buzzer (active)** | + | GPIO 33 | - to GND |
| **PIR (HC-SR501)** | OUT | GPIO 34 | input-only pin, fine |
| | VCC | **VIN / 5V** pin | output is 3.3V logic, safe for ESP32 |
| | GND | GND | |
| **LDR divider** | 3V3 to LDR to node to 10 kohm to GND | node to **GPIO 35** | darker = lower reading |
| **Button NS** | one leg | GPIO 4 | other leg to GND (internal pull-up) |
| **Button EW** | one leg | GPIO 15 | other leg to GND (internal pull-up) |
| **Servo SG90** (optional) | signal (orange) | GPIO 32 | red to **separate 5V supply**, brown to GND shared with ESP32 |

Change from the earlier plan: the approach buttons are on **GPIO 4 and GPIO 15** (not 2), because GPIO 2 is a boot-strapping pin that can block uploads.

## 2. Layout sketch

```
                  +-----------------------------+
 RC522  ----SPI---|  GPIO5/18/23/19/27          |
 LCD    ----I2C---|  GPIO21/22                  |
 LEDs (6) --220R--|  GPIO13,14,16 | 17,25,26    |   ESP32
 Buzzer ----------|  GPIO33                     |   (USB powered)
 PIR ------------>|  GPIO34                     |
 LDR divider ---->|  GPIO35                     |
 Buttons NS/EW -->|  GPIO4 / GPIO15             |
 Servo (opt.) ----|  GPIO32  (own 5V supply)    |
                  +-----------------------------+
```

## 3. Junction model

```
              North
                |
   LED NS-R/Y/G |
                |
 West ----------+---------- East     EW LEDs at the east/west side
                |
                |            [RFID scan point] placed before the junction
              South
```
- Mount the **NS LEDs** on the north side and the **EW LEDs** on the east side, so that "NS" and "EW" are obvious on camera.
- Put the **RC522** at a marked stopping point where the toy ambulance (tag taped underneath or on the roof) pauses 1 to 3 cm from the reader.
- Put the **NS and EW buttons** at the two approaches. Pressing one means "a vehicle is waiting on this road", then scan the tag within 20 seconds.
- Put the **PIR** facing the model crossing, and the **LDR** where you can cover it with a hand for the night-mode demo.

## 4. Power and electrical checks
1. Power the ESP32 from USB. Take 5V for the LCD and PIR from the ESP32 **VIN** pin (it carries USB 5V).
2. RC522 on **3V3 only**.
3. If the LCD stays blank, adjust the blue contrast screw on the backpack, then try I2C address 0x3F instead of 0x27 in the code.
4. If your LCD backpack pulls SDA/SCL up to 5V, use a bidirectional level shifter between it and GPIO 21/22.
5. Servo: separate 5V supply, ground tied to the ESP32 ground. Never power it from 3V3.
6. LEDs: always one 220 ohm resistor per LED.
7. Buzzer: if it is faint or the ESP32 resets when it sounds, drive it through an NPN transistor (BC547 or 2N2222, 1 kohm to the base, emitter to GND, buzzer between 5V and collector).
8. PIR needs 30 to 60 seconds to warm up after power-on, and false triggers are normal during that time.

## 5. Bring-up order (test each step before the next)
1. **Upload and boot:** all-red lamps come on, LCD shows PRIORITY-X, Serial Monitor (115200) prints `BOOT`.
2. **Lamps:** watch the normal cycle (NS green 10 s, yellow 3 s, all-red 2 s, then EW). Never two greens together.
3. **RC522:** Serial prints `RC522 version register: 0x92 (found)` (0x91 or 0x92 are normal). If it says NOT FOUND, recheck the SPI wires and 3.3V.
4. **Provision tags** with `provision_tags.ino`: send `1` to `4`, then touch a tag to the reader each time.
5. **Main firmware:** press an approach button, scan a provisioned tag, and watch yellow, all-red and green corridor.
6. **Serial tests:** `n`, `e`, `p`, `f`, `r`, `w`, `s` (see the header of `priority_x.ino`).
7. **Dashboard:** read the IP from the Serial log (or join Wi-Fi `PRIORITY-X`, password `priorityx1`, and open `192.168.4.1`).
8. **LDR:** open the Serial log, cover the LDR, and adjust `LDR_DARK` and `LDR_LIGHT` in the code to match.

## 6. Arduino IDE setup
- Board: **ESP32 Dev Module** (ESP32 core by Espressif).
- Libraries: **MFRC522**, **LiquidCrystal_I2C**, **ESP32Servo** (only if you set `USE_SERVO 1`).
- Folder layout: each sketch folder must have the same name as its `.ino` file:
  - `priority_x/priority_x.ino` + `priority_x/px_crypto.h`
  - `provision_tags/provision_tags.ino` + `provision_tags/px_crypto.h`
- Edit `PX_SECRET` in `px_crypto.h`: use the same 16 bytes in both folders.
- Edit `WIFI_SSID` and `WIFI_PASS` in `priority_x.ino`.

## 7. Common problems
| Symptom | Fix |
|---|---|
| Upload fails or hangs | Hold the BOOT button while "Connecting..." shows, and disconnect the GPIO 15 button during upload |
| RC522 NOT FOUND | Check wires, 3.3V power, and that SS is on GPIO 5 |
| "KEY FAIL" on a tag | The tag is not a MIFARE Classic with the default key |
| "BAD MAC" on every tag | The `PX_SECRET` differs between the two sketches, or the tag was not provisioned |
| "REPLAY" on a tag you just provisioned | Send `c` in the Serial Monitor to clear stored counters |
| LCD blank | Contrast screw, I2C address 0x3F, check VIN to VCC |
| Servo jitters or ESP32 resets | Use the separate 5V supply with a shared ground |
