# Electrical part of the flipdot clock

Polish version: [elektryka.md](elektryka.md)

This document is based on the program code, photos of the board, the FP2800A datasheet and the ESP32 documentation. There was no schematic of the board, so anything the code does not say is listed in [To check on the board](#to-check-on-the-board).

## The board

Flip-Clock Matrix rev02, authors as printed on the board: Tomasz Machnik, Staszek Karcz, Jan Mrzyglod, 2025.

![The clock with the SCD30 sensor](img/clock_beta.jpg)

Components from the left:

| Component | Marking | Role |
|---|---|---|
| `INPUT` connector | J1 | 12V, EN, LD, CLK, DAT, GND |
| Red BabyBuck AP63203 module | | 3.3 V converter |
| ESP32 module with an OLED display | HW-724 | control, equivalent of the Lolin32 OLED |
| Buttons | TIME, TEMP, RH%, CO2 | screen selection, resistors R1–R4 next to them |
| Light sensor | U3, OPT101 | photodiode with an amplifier |
| Chip in an SO-8 package | U7 | comparator of the light sensor |
| SCD30 sensor | U6 | CO2, temperature, humidity |
| Blue potentiometer | | light threshold below which the matrix stops switching |
| GPS module GY-NEO6MV2 (u-blox NEO-6M) with an antenna | U5 | time |
| `OUTPUT` connector | J2 | the same signals as `INPUT` |

### The flipdot panel

Under the clock board is the green board of the flipdot panel, marked `FP-2.7"`.

![Front of the panel: the 28 × 9 matrix and the driver chips](img/panel_front.jpg)

*Photo with the original program, from before the texts were centered. This unit is missing three flaps in the top row.*

![Back of the panel: two diodes at every dot](img/panel_back.jpg)

| Component | Marking | Role |
|---|---|---|
| FP2800A | U2, U4 | coil drivers |
| MC74HC595AN | U3, U5 | shift registers |
| CD74HC14E | U1, U6 | inverters with Schmitt-trigger inputs |
| MC7812CT | | 12 V regulator, screwed to a metal plate |
| Two 14-pin connectors | | signals `+VZ`, `EN`, `LOAD`, `CLK`, `DATA`, `GND` |
| Screw terminals | | power supply |
| Diodes | 2 per dot, 504 in total | separate the set and reset currents |

The markings on the back number the columns from `K1` to `K28`, and the rows from the top: `G`, `7` down to `1`, `D`. The program counts them differently: x from 0 to 27 and y from 0 to 8.

## Wiring

![Connections between the modules and the ESP32](img/wiring.svg)

| GPIO | Signal | Direction | Goes to | Notes |
|---|---|---|---|---|
| 26 | `~DATA` | output | flipdot inverter | serial data, inverted |
| 25 | `~CLK` | output | flipdot inverter | register clock, inverted |
| 15 | `~LOAD` | output | flipdot inverter | register latch, inverted; strapping pin |
| 16 | `~EN` | output | flipdot inverter | turns on the coil current, inverted |
| 12 | SDA | bidirectional | SCD30 | I²C, address 0x61, 50 kHz; strapping pin |
| 14 | SCL | output | SCD30 | |
| 5 | SDA | bidirectional | OLED | I²C, address 0x3C; strapping pin |
| 4 | SCL | output | OLED | |
| 13 | RX2 | input | TX of the GPS module | 9600 baud, 8N1 |
| 0 | TX2 | output | RX of the GPS module | the program sends nothing here; strapping pin |
| 36 | buttons | analog input | resistor ladder | GPIO36 is input only |
| 39 | photodiode | digital input (two states) | comparator output | GPIO39 is input only |

The pins are set in `config.hpp`, and the GPS pins in `flipdot_clock_esp.ino`.

## How a flipdot works

Every dot has two sides, a bright one and a dark one, and a magnet. Under it is a coil. A short current pulse flips the dot, and the direction of the current decides to which side.

![The direction of the current flips the dot](img/current_direction.svg)

### Selecting a dot

The coils are connected in a matrix of 28 columns × 9 rows. One FP2800A chip selects the row, the other one the column. They get opposite states, so current flows only through the coil at the crossing.

![Addressing a single dot](img/matrix.svg)

### Signal path

The ESP32 sends only four signals. Two shift registers turn them into addresses for the FP2800A chips.

![Signal path from the ESP32 to a dot](img/signal_path.svg)

The program sends the column byte (X) first, then the row byte (Y). In an ordinary chain of two registers the first byte ends up in the farther one, which is why the columns are drawn at register 2.

### What is in a byte

| Bit | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|---|
| Meaning | unused | D | unused | B1 | B0 | A2 | A1 | A0 |

- **D** is the output state: 1 = HIGH (sources current), 0 = LOW (sinks current).
- **B1 B0** is the output group from 0 to 3 (*digit* in the datasheet).
- **A2 A1 A0** is the output within the group: A = 1, B = 2 … G = 7.

Example for the dot x = 0, y = 0:

| | Byte X (output 1D) | Byte Y |
|---|---|---|
| Set | `0x0C` = D 0, address 12 | `0x59` = D 1, address 25 (output 3A) |
| Reset | `0x4C` = D 1, address 12 | `0x1A` = D 0, address 26 (output 3B) |

### Waveforms

States recorded from the real driver code, run on a computer, while setting the dot x = 0, y = 0:

![Pin waveforms for a single dot](img/waveforms.svg)

1. **Sending 16 bits**, most significant bit first: 1.6 ms.
2. **Latching** (`~LOAD` low for 50 µs): the addresses appear at the FP2800A inputs. After another 50 µs they are stable.
3. **Pulse** (`~EN` low for 1 ms): current flows through the coil.
4. **Pause** of 1 ms.

One dot takes about 3.7 ms, and the whole screen (252 dots) about 0.93 s. The program remembers the previous image and flips only the dots that have changed. After power-up it does not know their positions, so the startup animation first sets and resets all of them.

### FP2800A output table

Columns:

| x | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| output | 1D | 1F | 1C | 1B | 1A | 1E | 1G | 2D | 2C | 2F | 2B | 2A | 2E | 2G |

| x | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| output | 3G | 3E | 3F | 3D | 3C | 3B | 3A | 0G | 0E | 0F | 0D | 0C | 0B | 0A |

Rows have separate outputs for setting and resetting:

| y | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| set | 3A | 1G | 1F | 1E | 1D | 1C | 1B | 1A | 3E |
| reset | 3B | 2G | 2F | 2E | 2D | 2C | 2B | 2A | 3F |

### Matrix schematic

![Schematic of the 28 × 9 matrix: outputs and pins of both FP2800A chips, the coil and two diodes of every dot, current for set and reset](img/matrix_schematic.svg)

The same schematic as a [PNG](img/matrix_schematic.png).

Every dot has two diodes, connected in opposite directions. They share a common point on one side and have separate connections on the other. This is visible in the photo of the back of the panel, where the black band (cathode) is at the top on one diode and at the bottom on the other. The diodes separate the set and reset currents and keep them out of neighboring coils. Similar panels are described by [Hackaday](https://hackaday.io/project/180058/log/194512-how-i-drive-the-flipdots) and [RevSpace](https://revspace.nl/Flipdot).

![Close-up of the back of the panel: two diodes in opposite directions at every dot and pairs of row lines](img/panel_diodes.jpg)

If the columns or rows are mixed up on another panel, change `x_to_fp_addr()` and `y_to_fp_addr()` in `flipdot_interface.cpp`.

## Power supply

Values for the FP2800A from the [datasheet](https://reaktor23.org/projects/flipdot/fp2800-datasheet.pdf):

| Parameter | Value |
|---|---|
| Logic VCC | 4.5–5.5 V |
| Coils VS | typically 26 V, max. 27.5 V (absolute maximum 30 V) |
| VS current | typically 350 mA, max. 370 mA (absolute maximum 500 mA) |
| HIGH level at an input | from 2 V |
| Pulse duty cycle | max. 50% at 25 °C, 25% at 80 °C |

- **The clock runs from 12 V DC, a 1.5 A power supply is enough.** Check the polarity before connecting it.
- The board has a 12 V rail and the panel has a 12 V regulator (7812), so the coils work with 12 V at most. The datasheet gives 26 V as the typical value for the chip, not for this panel. Do not connect 26 V without checking the panel.
- The 7812 regulator needs about 14.5 V or more at its input to give a full 12 V. If the 12 V supply goes through it, the coils get less, about 10 V. If the dots flip unreliably, measure this voltage first.
- Current flows through one dot at a time, so the coil supply does not have to be large.
- The program gives a duty cycle of about 27% (1 ms out of 3.7 ms). This is safe at room temperature, but slightly too much at 80 °C.
- The grounds of the ESP32, the 5 V logic and the coil supply must be connected.

## Other modules

### Buttons

Four buttons give different voltages on one pin. The program compares the raw converter reading (0–4095):

| Reading | Button | Value recorded in the code by the author |
|---|---|---|
| 0–349 | time | 0 |
| 350–1999 | temperature | 1800 |
| 2000–2699 | humidity (5 s: saved readings) | 2259 |
| 2700–3199 | CO2 (5 s: settings) | 2910 |
| from 3200 | nothing pressed | – |

With no button pressed, the voltage must be close to 3.3 V. The voltages in the variable names (`volt_1_1` and so on) no longer match the thresholds; the numeric values are what counts.

### Photodiode

The U7 comparator compares the signal from the OPT101 sensor with the threshold set by the blue potentiometer. It gives about 2.5 V when it is dark and about 0 V when it is light. So GPIO39 gets a digital signal: light or dark. The program still reads it with `analogRead`, because 2.5 V is almost exactly the lowest voltage that the ESP32 is sure to take as high (0.75 of the supply voltage, about 2.48 V). Above a reading of 2000 the clock shows a moon and "zzz" and stops flipping the dots.

### GPS

The program reads the time from the NMEA **ZDA** sentence (UTC date and time), 9600 baud, 8N1. It accepts both versions: **`$GPZDA`** (GPS alone) and **`$GNZDA`** (several satellite systems at once, e.g. GPS and Galileo). Other sentences, such as GGA and RMC, are ignored.

```
$GPZDA,174233.000,31,12,2026,,*51
$GNZDA,174233.00,31,12,2026,00,00*7F
```

| Part | Meaning |
|---|---|
| `$GPZDA` or `$GNZDA` | name of the sentence |
| `174233.000` | UTC time, `hhmmss`, with any number of digits after the dot |
| `31,12,2026` | day, month, year |
| two last fields, empty or `00` | time zone, not used: the clock has its own setting |
| `*51` | checksum, different in every sentence; a sentence with a wrong or missing one is skipped |

A module without a signal sends empty fields or an old date. The program ignores dates before 2025.

#### How to turn on ZDA

**The ZDA sentence has to be turned on in the GPS module.** From the factory the NEO-6M sends only GGA, GLL, GSA, GSV, RMC, VTG and TXT. Without ZDA the OLED keeps showing `FIX: NO`, even with a good signal. The clock sends nothing to the module, so do this once over UART, before connecting it. In the finished clock it is already turned on.

1. Connect the GPS module to a computer through a USB–UART adapter with 3.3 V signals: TX to RX, RX to TX and GND to GND.
2. Open the port at 9600 baud and check whether `$GPZDA` or `$GNZDA` appears every second. If it does, nothing has to be changed.
3. If not, turn on ZDA in one of two ways:
   - **In [u-center](https://www.u-blox.com/en/product/u-center) (Windows):** choose the port and 9600 baud, then click the places 1 to 5 in the picture below.
   - **From any serial terminal:** send `$PUBX,40,ZDA,0,1,0,0,0,0*45` ending with CR and LF.
4. Check that ZDA now appears every second.
5. Save the settings in the module, otherwise they are lost without power: in u-center this is place 6 in the picture.
6. Disconnect the power for a longer while and check whether ZDA is still sent. A module without non-volatile memory or a working battery forgets the setting.

Where to click in u-center to turn on ZDA:

1. Open the configuration window with this toolbar button, or with `View` → `Configuration View`.
2. Choose `MSG (Messages)` on the list.
3. **Open the `Message` list and choose `F0-08 NMEA GxZDA`**, in older versions of the program `F0-08 NMEA ZDA`.
4. **At `UART1` tick `On` and enter 1.** The UART port itself is on by default, but every sentence has its own box here. For ZDA it is empty from the factory, and ticking it turns the sentence on.
5. Press `Send`.
6. To save, choose `CFG (Configuration)`, `Save current configuration`, all the devices on the list, and press `Send` again.

![u-center: the Configure window with MSG (Messages) and numbers 1 to 6 at the places to click](img/u_center_messages.png)

This is the window with ZDA turned on. Here it was opened with `View` → `Messages View`, `UBX` → `CFG` → `MSG`, but the fields are the same.

![u-center: the message F0-08 NMEA GxZDA chosen, On ticked at UART1 with the value 1](img/u_center_zda.png)

*Source: OzzMaker, [How do I enable the ZDA NMEA sentence?](https://ozzmaker.com/faq/how-do-i-enable-the-zda-nmea-sentence/), unchanged. The rights to the screenshot belong to its author.*

The text console shows the sentences sent by the module. This example has no `ZDA` lines, so here the sentence would still have to be turned on.

![u-center: the Text Console button and a list of NMEA sentences](img/u_center_console.jpg)

*The picture with numbers and the console: Nate, SparkFun Electronics, [Getting Started with U-Center for u-blox](https://learn.sparkfun.com/tutorials/getting-started-with-u-center-for-u-blox/all), license [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). The first one is modified, under the same license: the list with the ZDA sentence chosen, the tick at `UART1`, the red frames and the numbers were drawn in. The second one is unchanged. They show a NEO-M8P, a newer module, so the lists of a NEO-6M can look slightly different.*

Other modules need the command from their own documentation.

## Recommendations

| Risk | What to do |
|---|---|
| **A coil under constant current.** During startup and programming, GPIO16 is not an output yet. If the inverter input is pulled LOW at that time, `EN` turns on and a coil can overheat. | A resistor of about 10 kΩ from `~EN` to 3.3 V. The FP2800A datasheet also recommends an RC circuit that limits the pulse time. |
| **The ESP32 does not start.** HIGH on GPIO12 at startup switches the flash supply to 1.8 V, and the SDA line is usually pulled up. | If this happens, move the SDA of the sensor to another pin, e.g. GPIO27, and change `SCD30_SDA`. |
| **The GPS blocks startup.** LOW on GPIO0 at startup turns on the programming mode. | Do not connect the wire from GPIO0 to RX of the GPS module. The program does not use it. |
| **Signals too low for 5 V logic.** The ESP32 gives 3.3 V. | The panel has CD74HC14E inverters, which are HC, not HCT. With a 5 V supply the threshold can be close to 3.3 V. The clock works, but if it ever loses signals, replacing them with 74HCT14 will help. |
| **Voltage too high on the pins.** The ESP32 does not tolerate 5 V. | Signals from the GPS, SCD30, buttons and comparator must not exceed 3.3 V. |
| **Power supply too weak.** The clock restarts over and over, and the serial port shows `Brownout detector was triggered`. WiFi draws the most current when it turns on. | A power supply of at least 1.5 A. With USB, a short cable straight to the computer, without a hub. Check that nothing is shorted. |

## To check on the board

- The supply voltage of the inverters and registers (U1, U3, U5, U6).
- The voltage at the VS pin of the FP2800A chips (10 to 12 V expected) and the coil current.
- The permitted voltage at the `+VZ` terminals.
- Which register controls the columns. The drawing in `Readme.md` shows X in the register closer to the ESP32, while the sending order in the code means that X ends up in the farther one.
- The values of the button resistors.
- Whether the GPS module keeps the ZDA setting after a longer time without power.
- Whether `~EN` has a pull-up resistor and whether there is an RC circuit.

## Sources

- Photos of the clock board and of both sides of the panel
- Code: `config.hpp`, `flipdot_interface.cpp`, `flipdot_clock_esp.ino`, `gps_interface.cpp`, `scd30_interface.cpp`, `oled_display.cpp`
- [FP2800A datasheet](https://reaktor23.org/projects/flipdot/fp2800-datasheet.pdf)
- Descriptions of similar panels: [Hackaday](https://hackaday.io/project/180058/log/194512-how-i-drive-the-flipdots), [RevSpace](https://revspace.nl/Flipdot)
- GPS protocol: [u-blox 6](https://microcontroller-course.web.cern.ch/Project_Material/resources/u-blox6_ReceiverDescrProtSpec_GPS.G6-SW-10018_Public.pdf), [u-blox 8/M8](https://cdn.sparkfun.com/assets/0/9/4/3/5/u-blox8-M8_ReceiverDescrProtSpec__UBX-13003221__Public.pdf)
- u-center screenshots: [SparkFun](https://learn.sparkfun.com/tutorials/getting-started-with-u-center-for-u-blox/all), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)
- Turning on ZDA: [OzzMaker](https://ozzmaker.com/faq/how-do-i-enable-the-zda-nmea-sentence/)
- GPS module: [NEO-6 datasheet](https://microcontroller-course.web.cern.ch/Project_Material/resources/NEO6MV2_GPS_Module_Datasheet.pdf)
- [Espressif: Boot Mode Selection](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html)
