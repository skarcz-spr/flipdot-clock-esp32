#pragma once

#include <WebServer.h>

// Page for finding faults without the USB cable, only in the home network and with
// the password of the WiFi: http://clock.local/test. No other page leads to it.
//
// The password is checked like on the update page and never leaves the browser.
// After that every request has a number and an HMAC made with the password, so
// a request seen on the way cannot be changed or sent again.

enum ClockTest {
  TEST_DOTS,    // all dots of the matrix
  TEST_ALERT,   // the CO2 alert for a moment
  TEST_OLED,    // all pixels of the small display
  TEST_RESTART,
  TEST_FREEZE,  // stop the main loop, the watchdog should restart the clock
};

// What only the main program knows
struct TestState {
  bool sensor_works;
  float co2, temperature, humidity;
  bool dark;
  int light_level;      // from the ADC, 0 to 4095
  int button_level;
  int pressed;          // 0 to 3 like in ClockButtons, -1 = no button
  int last_press;       // the same for the last press
  int last_press_level;
  long internet_time_s; // how long ago the time came from the internet, -1 = not since the start
};

// run: starts the test, returns false if the clock is busy with something else
void test_page_init(TestState (*state)(), bool (*run)(ClockTest test));

void test_page_send(WebServer &server);
void test_page_login(WebServer &server);
// Everything the page shows; also starts tests
void test_page_state(WebServer &server);

// Call often: a restart waits until the page has got the answer
void test_page_update();
