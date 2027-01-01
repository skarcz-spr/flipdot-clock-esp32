# Software of the flipdot clock

Polish version: [oprogramowanie.md](oprogramowanie.md)

Both diagrams are based on the code of the program. The [Files](../Readme.md#files) table in the Readme says what each file does, and the pins and wiring are in the [electrical part](electrical.md).

## Modules and the flow of data

![Modules of the program: from GPS, the SCD30 sensor, buttons, WiFi and the browser, through the main loop, to the matrix, the OLED display and flash memory](img/software_modules.svg)

PNG file: [software_modules.png](img/software_modules.png)

- `flipdot_clock_esp.ino` connects all modules. Only this file decides what the matrix shows and when.
- The SNTP library built into the ESP32 core gets the time from NTP. `time_server` gives it the servers to ask. The library tells the program when the time has been set.
- `clock_name` keeps the name of the clock. `ap_portal` uses it for the address in the home network and for the names of its own networks. It is not in the diagram.
- `wifi_manager`, `dhcp_filter`, `time_server`, `clock_name` and `ap_portal` also save their own settings in flash.
- `update_page` writes the new program to the free slot in flash, next to the running one.
- `test_page` shows the state of the clock in the browser and starts tests, and `messages` keeps the last messages for it ([description](../Readme.md#test-page)). The file `messages` is not in the diagram.
- `config.hpp` has the pins, times and defaults for the other files. `util.h` has small helper functions. They are not in the diagram.

## Main loop

![Main loop: start, waiting for the time and six repeated steps, and below them the background work, GPS reception and the order of the screens on the matrix](img/main_loop.svg)

PNG file: [main_loop.png](img/main_loop.png)

The picture changes every 5 seconds, but the buttons and the network are checked about every 50 ms. That is why a press of a button works at once.

Flipping the dots stops the loop: a change of the whole screen takes almost a second. Lines from GPS are still received during that time, because reception runs beside the loop.

The [watchdog](../Readme.md#watchdog) (`watchdog.cpp`) is not in the diagrams. It gets a signal with every round of the background work, and if there is none for 30 seconds, it restarts the clock.
