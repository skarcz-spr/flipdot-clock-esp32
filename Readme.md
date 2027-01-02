# ESP32 flipdot clock
An ESP32 clock using GPS or WiFi for the time source. It also integrates the SCD30 CO2, humidity, and temperature sensor. It will display the time on a flipdot display.

![Flip-Clock Matrix with the SCD30 sensor](docs/img/clock_beta.jpg)

## User manual
- English: [PDF](docs/user_manual.pdf)
- Polish: [PDF](docs/instrukcja_obslugi.pdf)

## Building
The clock uses the [Wemos Lolin32 ESP32 OLED](https://github.com/pjpmarques/LOLIN-ESP32-OLED) board (marked `HW-724`). In the Arduino IDE select `WEMOS LOLIN32`. More links and related schematics: [The ESP32 board](docs/electrical.md#the-esp32-board).
Dependencies (libraries):
- Sensirion I2C Scd30
- Adafruit GFX
- Adafruit SSD1306

The same with `arduino-cli`, in the folder of the project (it must be named `flipdot_clock_esp`, like the `.ino` file):
```
arduino-cli compile --fqbn esp32:esp32:lolin32 .
arduino-cli upload --fqbn esp32:esp32:lolin32 -p PORT .
```
The current version was compiled with version 3.3.13 of the ESP32 core. The program takes 93% of its 1280 KB partition. The saved readings are in a separate partition, so a bigger program does not take their place.

A clock that already has a version with the update page can be updated [without the cable](#updating-over-wifi).

Tested on a real clock:
- 31 December 2026: start, WiFi, network time, the matrix texts and animations, the page with the readings and its buttons, saved readings and the CSV file, the SCD30 sensor.
- 2 January 2027: [updating over WiFi](#updating-over-wifi), the [watchdog](#watchdog), the [test page](#test-page), the [name of the clock](#name-of-the-clock) and setup from a phone. The GPS module sends about six sentences a second and none was damaged. Version 1.3 reads RMC from it, but the module had no satellite signal yet, so the time from GPS is not confirmed.
- The same program file and updating over WiFi work on boards with two versions of the chip: ESP32-D0WD-V3 (revision 3.1) and the older ESP32-D0WD (revision 1.0).

Not tested on a real clock yet: the time from GPS, the CO2 alert in bad air, the TIME, TEMP and RH% buttons and the photodiode with the current version, the choice of another time server, `Clock-Data` with two devices, and a run of many days.

### Files
| File | What it does |
|---|---|
| `flipdot_clock_esp.ino` | start, main loop, buttons, time sources, what the matrix shows and when |
| `config.hpp` | pins, times, names and passwords of the networks, defaults |
| `clock_display.cpp`, `minifont.h` | drawing texts for the matrix, letters and digits |
| `flipdot_interface.cpp` | driver of the matrix |
| `animations.cpp` | startup animation and falling blocks |
| `oled_display.cpp` | small OLED display |
| `scd30_interface.cpp`, `gps_interface.cpp` | CO2 sensor, GPS |
| `co2_alert.cpp` | CO2 alert and its settings |
| `data_log.cpp` | readings from the last 30 days in flash |
| `time_zone.cpp` | time zone and its settings |
| `time_server.cpp` | servers for the time from the internet and the chosen one |
| `clock_name.cpp` | name of the clock: its address and the names of its networks |
| `wifi_manager.cpp` | connecting to WiFi, `config` over serial |
| `dhcp_filter` | refuses addresses from a router without internet |
| `ap_portal.cpp` | networks for the phone, web server, `clock.local` |
| `web_page.cpp`, `setup_page.cpp`, `data_page.cpp` | common look, setup page, page with the readings |
| `update_page.cpp` | updating the program over WiFi |
| `test_page.cpp`, `messages.cpp` | [test page](#test-page), the last messages of the program |
| `watchdog.cpp` | restarting the clock when the program is stuck |
| `tests/` | [tests](#tests) on a computer, not a part of the program |

### Tests
```
./tests/run.sh
```
These tests run on a Mac (with the Xcode command line tools and Python 3), without the clock, in less than a minute. They compile the real files of the program with stand-ins for the hardware and check GPS sentences, time zones, skipping readings without CO2, the CO2 alert, the matrix screens, saved readings with power cuts, the statistics and CSV, the web server, WiFi setup, the update and the test page. They cannot check the hardware itself: the matrix, the sensor, the OLED display, real WiFi and GPS, flash memory and the watchdog.

After a power cut exactly while a reading is being saved, about 1 in 256 damaged readings is not recognized, because its checksum has 8 bits. The tests allow for that.

### How the program works
![Modules of the program: from GPS, the SCD30 sensor, buttons, WiFi and the browser, through the main loop, to the matrix, the OLED display and flash memory](docs/img/software_modules.svg)

The main loop step by step and more about the modules: [docs/software.md](docs/software.md) ([Polish version](docs/oprogramowanie.md)).

## Pinout
The pinout for the peripherals is defined in the `config.hpp` file.

The clock is powered with 12 V DC, and a 1.5 A power supply is enough. Check the polarity before connecting it.

Wiring, power supply and an illustrated explanation of how the flipdot is driven: [docs/electrical.md](docs/electrical.md) ([Polish version](docs/elektryka.md)).

## Feature details
### Startup animation
![Startup animation: a space invader walks in, blinks, waves, jumps and explodes, then a laser uncovers AGH](docs/img/startup_animation.gif)

After power-up the clock plays an animation that takes about 21 seconds. It begins with a line that switches every dot on and off, so a dot that is stuck is easy to spot. The animation is in `animations.cpp`. It can be played again with the `Invader` button on the [readings page](#buttons-on-the-page).

### Falling blocks
![Falling blocks: blocks fall from the top, fill three rows, the rows blink and disappear from the middle](docs/img/demo_tetris.gif)

The `Tetris` button on the [readings page](#buttons-on-the-page) plays this animation. It takes about 20 seconds, and then the clock returns to the screen it showed before.

### Buttons and screens
| Button | Short press | Held for 5 seconds |
|---|---|---|
| TIME | the time; also hides the CO2 alert | – |
| TEMP | `Temp.` and the temperature in turns | – |
| RH% | `RH%` and the humidity in turns | opens `Clock-Data`, the network with the [saved readings](#saved-readings) |
| CO2 | `CO2:`, the value and the time in turns | opens `Clock-Setup`, the network with the [settings](#setup-from-a-phone) |

The screens change every 5 seconds. The chosen one stays until another button is pressed, and after power-up the clock starts with the time. A short press also turns on the OLED display.

![All screens of the matrix: time, readings, no sensor, dark, CO2 alert, WiFi setup, the download of the saved readings, the IP address and the update of the program](docs/img/matrix_screens.png)

Until the time is known, the clock shows the readings one after another, and during a [CO2 alert](#co2-alert) the warning comes first:

![Screens of the matrix when the time is not known: label and value of temperature, humidity and CO2, and during a CO2 alert the warning, CO2, temperature and humidity](docs/img/matrix_no_time.png)

All texts are centered, and the first and the last column of the matrix stay free. The time from 10:00 to 23:59 always begins in the second column, and the minutes keep their places when a narrow 1 comes or goes. The moon has its own place, and the animations use the whole matrix.

In `minifont.h` a few characters stand for pictures: `(` is the moon, `Z` is "zzz", `v` is the check mark, `h` is the thin H of `RH%` and `/` is the percent sign of the download progress.

#### IP address on the matrix
The address is shown as four numbers in turns, 2 seconds each. A dot after a number means that more follow: `192.` `168.` `88.` `2`.

![The IP address on the matrix after connecting to the home WiFi and after opening Clock-Setup](docs/img/ip_address.png)

- After connecting to the home network, from the setup or for the first time after power-up: `WIFI ✓` for 3 seconds, the address, then the normal screen. It is not shown again when the connection comes back after a break, only when the first address gave no time and the clock got [another one](#ntp).
- After opening `Clock-Setup` or `Clock-Data` with a button: `WIFI` or the download icon for 3 seconds, the address `192.168.4.1`, then `WIFI` or the icon stays.

A short press of any button ends it. In the dark it is shown only if the network was opened with a button. The times are `ADDRESS_MESSAGE_MS` and `ADDRESS_NUMBER_MS` in `config.hpp`.

### Time Source
#### GPS
If a GPS fix is acquired, the clock uses GPS time as the time source.

The clock reads the time from the NMEA sentence **RMC** (time, date and position, in UTC), at 9600 baud, 8N1. GPS modules usually send it by default, so nothing has to be set in the module. Both versions are accepted, **`$GPRMC`** (only GPS) and **`$GNRMC`** (several satellite systems at once, for example GPS and Galileo):

```
$GPRMC,174233.00,A,5200.00000,N,01900.00000,E,0.01,,311226,,,A*4B
```

| Part | Meaning |
|---|---|
| `$GPRMC` or `$GNRMC` | name of the sentence |
| `174233.00` | UTC time, `hhmmss`, with any number of digits after the dot |
| `A` | the module has a signal; `V` means no signal, and then the time is not used |
| `311226` | day, month and the last two digits of the year |
| the other fields | position, speed and course, not used |
| `*4B` | checksum, different in every sentence; a sentence with a wrong or missing one is skipped |

If the module also sends **ZDA** (`$GPZDA` or `$GNZDA`, for example `$GPZDA,174233.000,31,12,2026,,*51`), the clock reads the time from it instead. It has only the time, the date with a four-digit year and the time zone fields, which the clock does not use, because it has its own setting. When no ZDA comes for 10 seconds, the clock goes back to RMC.

If the OLED display keeps showing `FIX: NO`, put the antenna near a window. The first signal can take several minutes or more. The [test page](#test-page) shows if the sentences come: `no signal` means that the module works and waits for the satellites.

Up to version 1.0 the clock read only ZDA, which many modules send only after it is [turned on](docs/electrical.md#how-to-turn-on-zda). Since version 1.3 this is not needed.
#### NTP
If the clock is connected to a WiFi network, it uses NTP time to get the UTC time. It asks three servers, one after another, until one of them answers:

1. The one chosen on the setup page (`Clock`, then `Time server`):

   | Region | Server | Run by |
   |---|---|---|
   | Europe (default) | `tempus1.gum.gov.pl` | [Central Office of Measures (GUM)](https://gum.gov.pl/en/services/time-service), Poland |
   | North America | `time.nist.gov` | [NIST](https://tf.nist.gov/tf-cgi/servers.cgi), USA |
   | South America | `a.st1.ntp.br` | [NTP.br](https://ntp.br/), Brazil |
   | Asia | `ntp.nict.jp` | [NICT](https://jjy.nict.go.jp/tsp/PubNtp/index-e.html), Japan |
2. `pool.ntp.org`, many independent servers around the world.
3. `time.cloudflare.com`, which [answers from the nearest place](https://developers.cloudflare.com/time-services/ntp/).

The choice is saved right away and kept in flash. It does not change the time zone: all the servers give the same UTC time. The clock waits 15 seconds for a server before it asks the next one. After every new connection to the WiFi it begins with the chosen one again. The list is in `time_server.cpp` and the two backups are in `config.hpp` (the setup page has their names too). Do not add `time.google.com`: it spreads leap seconds over a whole day, so [it should not be mixed with other servers](https://developers.google.com/time/faq).

Tested on a computer with the code of the time library and simulated servers that do not answer. Not tested on a real clock yet.

If the clock is connected but gets no time for 50 seconds, it connects again and refuses the address from the router that gave the last one. This helps when two routers give out addresses in one network and one of them has no internet. The refused router is remembered after power-off. If no other router answers for 30 seconds, the clock takes the previous address again. The better fix is to turn off the DHCP server in one of the routers. The clock does not reconnect while one of its own networks is open or somebody is using the page with the readings.
#### Localtime
If GPS or NTP time has been acquired once, but it is no longer available, then the clock uses the ESP32's local time as the time source. This might drift over time.
#### Priority
The time sources are used in the following priority:
1. NTP
2. GPS
3. Localtime
#### No time available
If there is no time 15 seconds after the startup animation, the clock shows temperature, humidity and CO2 in turns. WiFi and GPS are still tried in the background, and the time appears as soon as it is known. Without the SCD30 sensor `---` is shown instead of the values.
#### Time zone
The default is Poland (`TIMEZONE` in `config.hpp`). It can be changed on the setup page: `Clock`, then `Use this phone's`. Under the name of the zone the page shows the next two clock changes: the date, the hour and by how much the clock moves. They are counted from the rule, so they are only for information and never have to be typed in. The clock keeps the time zone in flash and uses it for internet, GPS and phone time, for the 8:00–20:00 statistics and in the CSV file.

The clock has no table of time zones. The page finds the changes to and from summer time in the next 6 years with the phone's own data and makes a POSIX rule from them, and the clock checks that it understands the rule (`time_zone.cpp`). Zones with irregular changes, for example Greenland, get only the present offset, so there the button has to be used again after each change. The page then shows `No clock changes set`.

### WiFi configuration
The WiFi SSID and password can be changed over serial (115200 baud, line ending: New Line) by typing `config`, followed by the new SSID and password. There is no time limit for typing, and `cancel` leaves the settings unchanged.
The new settings are saved to the ESP32's flash storage only after a successful connection. If it fails within 20 seconds, the clock goes back to the previous network and asks again.

#### Setup from a phone
The clock can open its own WiFi network with a setup page:
- hold the CO2 button for 5 seconds, or
- wait: it opens by itself after power-up if no WiFi is configured, or if the saved one is unavailable for a minute.

Connect the phone to `Clock-Setup` (password `clock1234`) and open http://192.168.4.1. Three tiles switch between the WiFi, the CO2 alert (only if the sensor works) and the clock: the time, the [name](#name-of-the-clock), the time zone and the [time server](#ntp). The name, address and password are also shown on the OLED display and printed on serial. The matrix shows `WIFI` during the setup and adds a check mark (`WIFI ✓`) when the clock has connected. After that the matrix shows the [IP address](#ip-address-on-the-matrix). A short press of any button brings back the normal screens. If the network opened by itself, `WIFI` appears only after a phone connects to it, so the time and the readings stay visible. The network closes after 5 minutes (counted again from every connection attempt), or after a successful setup: when `Got it` is tapped under the address of the readings (2 minutes at most). If the readings in the home network are turned off or the sensor does not work, no address is shown and the network closes 5 seconds after the page has shown that the clock is connected (30 seconds if the phone does not answer). `Disconnect` closes it right away; it needs a second tap within 4 seconds, so that nobody disconnects by accident. All of this can be changed in `config.hpp`. Only 2.4 GHz networks are supported.

If the phone leaves `Clock-Setup` by itself during the setup, it is switching to another saved WiFi with internet. Turn off automatic joining of that network on the phone, so that there is enough time to enter the password and the settings, and turn it on again afterwards.

Without WiFi and GPS, the time can be set on the same page with the `Set time from this phone` button. The clock keeps it until the power is turned off. WiFi and GPS time have priority.

![Setup page: choosing a network, wrong password, connected, time](docs/img/wifi_setup.png)

The page is in `setup_page.cpp`, its requests are handled in `ap_portal.cpp`, and the look shared with the page with the readings is in `web_page.cpp`. Both pages need JavaScript.

#### Name of the clock
With two clocks in one home, each needs its own name. It is set on the setup page: `Clock`, then `Clock name` and `Save`. The name can have up to 15 characters: letters a–z, digits, and hyphens inside. Capital letters are changed to small ones. It is kept in flash (`clock_name.cpp`), and the default is `clock` (`HOME_NAME` in `config.hpp`).

For a clock called `kitchen`:
- the readings are at http://kitchen.local instead of http://clock.local,
- its own networks are `Clock-Setup-kitchen` and `Clock-Data-kitchen`, from the next time they open. The password stays the same,
- the name is on the browser tab, and in a wide window also above the matrix.

If two clocks keep the same name, the mDNS library should rename one of them, for example to `clock-2`, so it is better to give them names. Two real clocks with different names work in one network. Two with the same name have not been tested yet.

### Flipdot Matrix
Each flipdot pixel is connected to two flipdot controllers. The contorollers pass current through a coil, which puts the pixel into the correct orientation. Because of this, the X and Y controllers have to specify opposite voltage levels, so that current can flow through the coil.

Each flipdot controller is addressed via a shift register. The input to the shift register and flipdot controller is inverted.
```
            ┌────────┐     ┌────────┐    ┌──────────┐ 
            │Inverter│     │Shift   │    │Flipdot   │ 
            │        │     │Register│    │Controller│ 
 ~Data ────>│    Data│────>│IN      │    │Rows/Cols │ 
 ~CLK  ────>│    CLK │────>│CLK     │    │(FP2800A) │ 
 ~LOAD ────>│    LOAD│────>│LATCH   │───>│ADDR      │ 
 ~EN   ────>│    EN  │──┐  │        │  ┌>│EN        │ 
            └────────┘  │  └────────┘  │ └──────────┘ 
                        │              │              
                        └──────────────┘              
```
The flipdot matrix is controlled by shifting in two 8-bit words into shift registers. The word specifies the X (or Y) address and voltage level for the controller (HIGH/DRAIN). The word format is the following:
```
 ┌───────────────────┐                                                
 │ MSB       LSB     │     Sent MSB First                             
 │  V         V      │                                                
 │ ┌─┬─┬─┬─────┐     │    ┌──────────────┐           ┌──────────────┐ 
 └─│\│D│\│ADDR │     └──> │Shift Register│ ────────> │Shift Register│ 
   └─┴─┴─┴─────┘          └──────────────┘           └──────────────┘ 
    ∧ ∧ ∧   ∧               X Coordinates              Y Coordinates  
    │ │ │   │                                                         
    │ │ │   └─── 5 bit|row/column address                             
    │ │ └─────── 1 bit|unused                                         
    │ └───────── 1 bit|Data high/low                                  
    └─────────── 1 bit|unused                                         

```

After the X and Y data is loaded into the shift registers and latched, pulling the EN pin low will enable the flipdot controllers and flip a single pixel.

![Schematic of the 28 × 9 matrix: outputs and pins of both FP2800A chips, the coil and two diodes of every dot, current for set and reset](docs/img/matrix_schematic.svg)

The schematic ([PNG](docs/img/matrix_schematic.png)) is made from the tables in `flipdot_interface.cpp` and the [FP2800A datasheet](https://reaktor23.org/projects/flipdot/fp2800-datasheet.pdf). Every dot has two diodes in opposite directions, as the photo of the back shows. Similar panels are described by [Hackaday](https://hackaday.io/project/180058/log/194512-how-i-drive-the-flipdots) and [RevSpace](https://revspace.nl/Flipdot). The panel uses two FP2800A drivers, two 74HC595 shift registers and two 74HC14 inverters.

![Front of the panel: the 28 × 9 matrix and the driver chips](docs/img/panel_front.jpg)

*Photo taken with the original program, before the texts were centered.*

![Back of the panel: two diodes at every dot](docs/img/panel_back.jpg)

> [!NOTE]
> the X and Y coordinate addresses might not be in order on some flipdot displays. Check this if your lines/columns are out of order. The mapping for the flipdot display can be found in `flipdot_interface.cpp` under `x_to_fp_addr()` and `y_to_fp_addr()`.

### SCD30 CO2 Sensor
The project uses the Sensirion SCD30 CO2 sensor to take CO2, Temperature and Humidity readings. It communicates over I2C and uses the Sensirion library. A reading with 0 ppm of CO2 is not a real one, so the clock skips it and notes it in the messages on the [test page](#test-page).

When CO2 is selected with the button, the display shows the label, the value and the time in turns, 5 seconds each. The time is skipped if it is not known.

#### CO2 alert
When the clock shows the time and the air is worse than a threshold, it shows a blinking warning triangle, the value and the time in turns, 5 seconds each. If the time is not known, temperature and humidity take the place of the time. The threshold is compared with the median of the last 10 minutes, so short peaks are ignored, and the alert starts after about 5 minutes of bad air. It ends about 5 minutes after CO2 falls 100 ppm below the threshold. The TIME button hides it until the air gets better and then bad again.

The threshold is chosen on the setup page (see [Setup from a phone](#setup-from-a-phone)) and saved in flash: 800, 1000, 1400 (default) or 2000 ppm, or any own value from 400 to 10000 ppm. This is the range for which [Sensirion gives the accuracy of the SCD30](https://sensirion.com/products/catalog/SCD30). Below about 600 ppm the alert may never end, because fresh air has about 430 ppm. A switch on the same page turns the alert off and on, and the threshold is remembered.

![The CO2 alert part of the setup page](docs/img/co2_alert.png)

The thresholds on the list are rounded from published ventilation guidance, they are not medical limits:
- 1000 and 2000 ppm: [German Environment Agency](https://www.umweltbundesamt.de/sites/default/files/medien/4031/bilder/dateien/0_hygienic_guide_values_20220704_en.pdf) (below 1000 harmless, above 2000 unacceptable).
- 800, 1000 and 1400 ppm: close to the EN 16798-1 bedroom categories I, II and III (380, 550 and 950 ppm above outdoor air, [table in the REHVA Journal](https://rehva.eu/rehva-journal/chapter/new-health-comfort-promoting-cen-standard)), assuming about 420 ppm outdoors.

### Saved readings
Every minute the clock saves CO2, temperature and humidity in flash. The last 30 days are kept (`DATA_LOG_DAYS` in `config.hpp`), then the oldest readings are overwritten. They are written in groups of 10, so a power cut can lose the last 10 minutes. Readings taken before the time is known wait in RAM for up to 2 days.

There are two ways to see them.

**In the home network:** open http://clock.local (mDNS, or the clock's own [name](#name-of-the-clock)) or the IP address from the OLED display. This is on by default and can be turned off with the `Readings in home WiFi` switch on the setup page. Everyone in this network can see the readings, there is no password and no encryption, so do not forward the port to the internet. From there only the [buttons of the clock](#buttons-on-the-page) can be pressed and, with the WiFi password, the [program updated](#updating-over-wifi). The settings cannot be changed: all other requests are refused. The switch turns off the buttons and the update too. Some networks, for example for guests, do not let devices see each other.

All pages have an icon, a yellow clock (`ICON` in `web_page.cpp`, served as `/icon.png`). It is shown on the browser tab, in bookmarks and on the home screen of a phone, if the page is added there.

**Without a home network:** hold the RH% button for 5 seconds, connect the phone to `Clock-Data` (password `clock1234`) and open http://192.168.4.1. The matrix shows a download icon in the meantime. Two devices can connect at once, for example a phone and a computer (`DATA_AP_MAX_CLIENTS`). The network closes for both after 5 minutes without use or with `Disconnect`. The clock answers one of them at a time, so during a download the other one waits.

![Page with the readings: CO2 from 24 hours and 7 days, temperature, the question before disconnecting](docs/img/data_page.png)

In a window at least 1000 px wide, for example on a computer, the same page shows everything at once: CO2 in a frame like the matrix, a message with a window icon (`The air is good` with a green tick up to 1000 ppm, `Below your alert` with an orange mark from there to the alert threshold, `Open a window` with a red mark above it), the statistics and all three charts. Pointing at a bar shows its value above it. If the clock has its own [name](#name-of-the-clock), it is above the matrix.

![Page with the readings of a clock called kitchen on a computer: the buttons of the clock, CO2 now, statistics, and charts of CO2, temperature and humidity](docs/img/data_computer.png)

The message up to 1000 ppm, from there to the alert threshold, and above it:

![Three messages: The air is good with a green tick, Below your alert with an orange mark, Open a window with a red mark on yellow](docs/img/data_message.png)

- The gauge (on a computer: the row of dots) shows CO2 now, and the white mark is the alert threshold.
- The statistics are separate for 8:00–20:00 (`DATA_DAY_START` and `DATA_DAY_END` in `config.hpp`) and for the whole period: average, number of alerts and time above the threshold. They are calculated from all readings with the current threshold.
- The bars show the highest CO2 in an hour (24 hours), 6 hours (7 days) or a day (30 days). The white line under them marks 8:00–20:00. On a phone the text under each chart says what it shows and in which unit, and the dotted line is midnight. On a computer the units are next to the axes. The tiles show current values and switch to charts of temperature and humidity.
- `Download CSV` gives all readings from the last 30 days, whatever period is chosen on the page, with the columns `time` (local), `co2_ppm`, `temperature_c` and `humidity_percent`. In both networks the matrix shows the progress: the download icon, then steps of 10%, and `100%` for 3 seconds (`DOWNLOAD_DONE_MS`). Then it goes back to what it showed before, and a short press of a button ends it sooner. In the dark a download from the home network does not move the dots.
- The hours under the charts are in the time zone of the phone or computer. The 8:00–20:00 statistics and the CSV file use the time zone of the clock.

#### Buttons on the page
In the home network the page also has the buttons of the clock: `TIME`, `TEMP`, `RH%` and `CO2`, on a phone after tapping `Clock`, on a computer at the top. They work like a short press of the real buttons and change only what the clock shows, the page always shows CO2. `TIME` hides a visible CO2 alert too. The yellow one is chosen on the clock.

The sun means that it is light and the matrix works, the moon that it is dark and the matrix rests. Neither is shown when the clock is busy with its own network or does not answer.

The small satellite next to them is yellow when GPS has a signal and gray when it has none. It says nothing about the source of the time: in WiFi the clock takes the time from the internet also when the satellite is yellow. If it stays gray near a window, check on the [test page](#test-page) what comes from the [GPS module](#gps). On a computer, point at the sun, the moon or the satellite to see what it means.

![The panel with the buttons: with the sun and a yellow satellite when it is light and GPS has a signal, with the moon and a gray satellite when it is dark and there is no signal](docs/img/sun_moon.png)

![The buttons of the clock on a phone: the Clock button, the panel, and an animation being played](docs/img/clock_buttons.png)

`Invader` and `Tetris` play an animation on the matrix. Any button on the page or on the clock ends it sooner. Nothing is played in the dark, because the matrix is loud, or when the clock shows something about its own networks.

`Update`, on a computer the round button with an arrow, opens the page for [updating the program](#updating-over-wifi).

Everyone in the home network can press these buttons. The page opened from `Clock-Data` does not have them.

The log (`data_log.cpp`) uses the `spiffs` partition directly, without a file system. The default partition scheme of the board has it. The page is in `data_page.cpp`.

### Updating over WiFi
A new program can be sent from a browser in the home network, without the USB cable. The first version with this page has to be uploaded with the cable.

1. Change `FIRMWARE_VERSION` in `config.hpp`, for example from 1.0 to 1.1. The page shows the installed version at the top, also before the password, and the version in the chosen file.
2. Compile the program to a file, in Arduino IDE with `Sketch` → `Export Compiled Binary`, or:
   ```
   arduino-cli compile --fqbn esp32:esp32:lolin32 --export-binaries .
   ```
   Both replace [`build/esp32.esp32.lolin32/flipdot_clock_esp.ino.bin`](build/esp32.esp32.lolin32/flipdot_clock_esp.ino.bin). This file is in the repository, so without changes in the program it is enough to download it and skip steps 1 and 2.
3. Open http://clock.local/update (with the clock's own [name](#name-of-the-clock), if it has one), or use the `Update` button next to the [buttons of the clock](#buttons-on-the-page).
4. Enter the password of the home WiFi and choose `flipdot_clock_esp.ino.bin` from that folder (not `.merged.bin` or `.bootloader.bin`).
5. Press `Update` and keep the page open. The matrix shows an arrow pointing up and the progress, but not in the dark. Then the clock restarts by itself. Do not unplug it for 2 minutes.

The saved readings and the settings stay on the clock.

![The update page: the WiFi password, the chosen file, sending the program and the end of the update](docs/img/update_page.png)

- The page works only in the home network, with the `Readings in home WiFi` switch on and while `Clock-Setup` and `Clock-Data` are closed. If the WiFi has no password, updating is not available.
- The WiFi password is not sent: the browser uses it to answer a random question from the clock (HMAC-SHA256). The answer also covers the checksum of the file, so the file cannot be swapped on the way. The file itself is not encrypted. After 5 wrong passwords the page is blocked for a minute (`UPDATE_MAX_WRONG`, `UPDATE_BLOCK_MS`).
- The new program goes to the free one of two places in flash. If the sending is broken off or the checksum is wrong, the clock keeps the present program.
- The new program is accepted when at least a minute has passed since the start and the clock is connected to WiFi (`UPDATE_CONFIRM_MS`). If it restarts before that, the previous one comes back. If it gets stuck before that, the [watchdog](#watchdog) restarts the clock, so the previous one comes back too. If the new program runs but does not connect to WiFi, turn the power off and on to bring back the previous one.

Updating works on a real clock, also to an older version. The return to the previous program after a failure has not been tested there yet.

This is not ArduinoOTA: the clock does not appear as a network port in Arduino IDE.

### Watchdog
If the main loop is stuck for 30 seconds (`WATCHDOG_MS`), the clock restarts by itself. The settings and the saved readings stay, but up to 10 minutes of readings not yet written to flash can be lost. After such a restart the serial port says `[Watchdog] The clock was stuck and has been restarted.`

The loop tells the watchdog that it works during the background work, the animations, and while sending a page or a file and receiving a new program. New code that can keep the loop busy for longer has to call `watchdog_feed()`.

Tested on a real clock on 2 January 2027 with the button on the [test page](#test-page) that stops the main loop.

### Test page
For finding faults while the clock hangs on the wall, without the USB cable. Open http://clock.local/test (with the clock's own [name](#name-of-the-clock), if it has one) in the home network and enter the password of the home WiFi. No other page leads here, so the address has to be typed.

![The test page on a computer: program, time and WiFi, GPS, sensors, buttons, tests, messages and saved readings](docs/img/test_page.png)

- **State**, updated every 2 seconds: uptime (time since the last start), reason of that start, version, free memory, source of the time, WiFi signal, what comes from the GPS module, the sensors, the levels on GPIO36 and GPIO39, saved readings. A red dot means a fault. `Longest pause` is the longest time the main loop was busy, and after 30 seconds the [watchdog](#watchdog) would restart the clock.
- **Buttons**: the marks on the bar are the ranges from `button_of_level()`, and the yellow line is the level now.
- **Tests**: all dots, the CO2 alert for 20 seconds, all pixels of the OLED display, a restart, and stopping the main loop to check the watchdog. The tests of the matrix work in the dark too.
- **Messages**: the last 100 (`MESSAGES_KEPT`). They stay in RAM when the clock restarts, so after a fault they show what happened before it. Without power they are lost. New code adds one with `message()` from `messages.hpp`, which also prints it on the serial port.
- **Copy** takes everything as text. The password, the name of the WiFi and the position from GPS are not on the page.

The password is checked like on the [update page](#updating-over-wifi): it is not sent, and after 5 wrong ones both pages are blocked for a minute. Every request is signed with it (HMAC-SHA256) and has a number, so it cannot be changed or repeated by somebody else. The content of the page is not encrypted. If the WiFi has no password, the page is not available. It also needs the `Readings in home WiFi` switch on.

It cannot stop the program at a chosen line or show any variable, and it does not open when the clock has no WiFi. Then the serial port is still needed.

### All screens
The setup page (`Clock-Setup`, hold the CO2 button for 5 seconds):

![Fifteen screens of the setup page: WiFi, readings in home WiFi, CO2 alert, time and disconnecting](docs/img/all_setup_screens.png)

The page with the readings, with example data: 1–4 in the home network, 5–15 in `Clock-Data` (hold the RH% button for 5 seconds):

![Fifteen screens of the page with the readings: CO2, the buttons of the clock, temperature, humidity, missing readings and disconnecting](docs/img/all_data_screens.png)

### Photodiode
The photodiode is wired up through a comparator, so the pin gets a digital signal, where HIGH (~2.5V) indicates low light, and LOW (~0V) indicates enough light. This is used to save power and cycle counts on mechanical elements when the clock is too dark to read.

### OLED Display
Basic status information is displayed on the ESP32 dev board's built-in oled display. If no display is present, this feature will be ignored. Pins can be configured through `config.hpp`.

To avoid burn-in, the text is in a slightly different place every time the display turns on, and the display is on only for 3 minutes after power-up, after pressing any button and after connecting to a new WiFi network, and as long as one of the two networks for the phone is open.

## Credits
Contributors to the program:
- **Jan Mrzygłód** ([devBoi76](https://github.com/devBoi76)): author of the original firmware, [esp_flipdot_clock](https://github.com/devBoi76/esp_flipdot_clock), from February to July 2025. This project is based on it and keeps its full commit history.
- **Staszek Karcz** ([skarcz-spr](https://github.com/skarcz-spr)): this version.

Flip-Clock Matrix board (rev02, 2025): Tomasz Machnik, Staszek Karcz, Jan Mrzygłód.

## License
The code and documentation added in this repository are under the [MIT license](LICENSE). It does not cover:

- **Code from the original firmware** by Jan Mrzygłód, [devBoi76/esp_flipdot_clock](https://github.com/devBoi76/esp_flipdot_clock). It has no license yet, so the rights to it stay with its author. `git blame` shows which lines these are, mainly in `flipdot_interface`, `clock_display`, `gps_interface`, `scd30_interface`, `oled_display`, `minifont.h` and a part of `flipdot_clock_esp.ino`.
- **The matrix font** in `minifont.h`: based on [9x5 Matrix](https://fontstruct.com/fontstructions/show/514877/9x5_matrix) by Fontman7, [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/).
- **Screenshots of u-center** in `docs/img`: from SparkFun (`u_center_console.jpg`, `u_center_messages.png`), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), and from OzzMaker (`u_center_zda.png`), whose author keeps the rights. The sources are in the [electrical part](docs/electrical.md#sources).
