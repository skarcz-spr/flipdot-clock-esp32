#include <Wire.h>
#include <ctime>
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <WiFi.h>
#include <Arduino.h>
#include "dhcp_filter.hpp"
#include "esp_log.h"
#include <time.h>

#define SCREEN_H 9
#define SCREEN_W 28

#include "util.h"

#include "time_data.hpp"
#include "time_zone.hpp"
#include "time_server.hpp"
#include "clock_display.hpp"
#include "gps_interface.hpp"
#include "scd30_interface.hpp"
#include "oled_display.hpp"
#include "flipdot_interface.hpp"
#include "animations.hpp"
#include "config.hpp"
#include "wifi_manager.hpp"
#include "ap_portal.hpp"
#include "clock_name.hpp"
#include "co2_alert.hpp"
#include "data_log.hpp"
#include "messages.hpp"
#include "test_page.hpp"
#include "watchdog.hpp"



// uart config
const int RXD1 = 22;
const int TXD1 = 23;

const int RXD2 = 13;
const int TXD2 = 0;
const int GPS_BAUD_RATE = 9600;
#define GPS_UART Serial2

// current co2, temp, and humidity
float co2 = -100;
float temperature = -100;
float humidity = -100;
bool scd30_data_valid = false;

enum DisplayedContent {
  TIME,
  TEMPERATURE,
  HUMIDITY,
  CO2,
};
DisplayedContent displayed_content = TIME;

// Messages about the networks opened by the clock, shown instead of everything else
enum SetupMessage {
  MESSAGE_NONE,
  MESSAGE_WIFI,
  MESSAGE_OK,
  MESSAGE_DATA,
};
SetupMessage setup_message = MESSAGE_NONE;

// The IP address is being shown together with the message: its four numbers in turns
bool address_on_screen = false;
IPAddress address;
unsigned long address_since_ms = 0;
int drawn_address_step = -1;
// The user opened the network with a button, so they are looking at the clock
bool network_opened_by_button = false;

void show_address(IPAddress ip) {
  address = ip;
  address_since_ms = millis();
  address_on_screen = true;
}

// 0 = the message, 1 to 4 = numbers of the address, 5 = all was shown, -1 = no address
int address_step() {
  if (!address_on_screen) return -1;
  unsigned long elapsed = millis() - address_since_ms;
  if (elapsed < ADDRESS_MESSAGE_MS) return 0;
  return min((unsigned long)5, 1 + (elapsed - ADDRESS_MESSAGE_MS) / ADDRESS_NUMBER_MS);
}

// Progress of a CSV download or of an update of the program, shown on the matrix
bool download_on_screen = false;
int download_percent = 0;
unsigned long download_progress_ms = 0;

// The matrix is needed for something more important than an animation or a test
bool screen_is_busy() { return setup_message != MESSAGE_NONE || download_on_screen; }

// Started from the page in the home network
Animation animation = Animation::NONE;

// The CO2 alert is being shown in place of the time
bool alert_on_screen = false;
// ... and it is the turn of the picture with the blinking triangle
bool alert_picture_on_screen = false;

// 2.5V is high level. More than 2000 should be ok.
bool is_dark() { return analogRead(PHOTODIODE) > 2000; }

// Tests of the matrix started from the test page: pictures shown one after another
enum ScreenTest {
  SCREEN_TEST_NONE,
  SCREEN_TEST_DOTS,  // all dots on, all off
  SCREEN_TEST_ALERT, // the CO2 alert: picture, value, time, picture
};
ScreenTest screen_test = SCREEN_TEST_NONE;
unsigned long screen_test_since_ms = 0;
int drawn_test_step = -1;

// Number of the picture, -1 = no test
int test_step() {
  if (screen_test == SCREEN_TEST_NONE) return -1;
  bool dots = screen_test == SCREEN_TEST_DOTS;
  int step = (millis() - screen_test_since_ms) / (dots ? TEST_DOTS_MS : TEST_ALERT_MS);
  return step < (dots ? 2 : 4) ? step : -1;
}

// The last press of a button on the clock, for the test page
int last_press = -1;
int last_press_level = 0;

// 0 to 3 like in DisplayedContent, -1 = no button
int button_of_level(int level) {
  const int volt_0_55 = 350; // 1800
  const int volt_1_1 = 2000; // 2259
  const int volt_2_2 = 2700; // 2910
  const int volt_2_8 = 3200;

  if (level < volt_0_55) return TIME;       // 0 V
  if (level < volt_1_1) return TEMPERATURE; // 0,55-1,1V - button 1
  if (level < volt_2_2) return HUMIDITY;    // 1,1-2,2V - button 2
  if (level < volt_2_8) return CO2;         // 2,2-2,8V - button 3
  return -1;
}

DisplayedContent get_pressed_button() {
  int button = button_of_level(analogRead(DISPLAY_CONTROL_PIN));
  return button < 0 ? displayed_content : (DisplayedContent)button; // no button: keep the same
}

void on_gps_uart_rx();

// Set by the SNTP client when it receives the time
volatile bool ntp_synced = false;
// when it last came, 0 = not since the start
volatile unsigned long ntp_sync_ms = 0;
void on_ntp_sync(struct timeval *tv) {
  ntp_sync_ms = millis();
  ntp_synced = true;
}

void init_wire() {

  // init oled
  if (!try_init_oled(Wire)) {
    message("[OLED] init failed.");
  } else {
    message("[OLED] init success");
  }

  // init scd30
  scd30_init_success = try_init_scd30_sensor(Wire1);
  if (scd30_init_success == false) {
    message("[SCD30] init failed.");
  } else {
    message("[SCD30] init success.");
  }
}

// The startup animation takes about 15 s and is never broken off
bool startup_may_continue() {
  watchdog_feed();
  return true;
}

void setup() {
  Serial.begin(115200);
  messages_init();
  watchdog_init();

  // flipdot
  flipdot_init();

  // init screen
  screen_chars[n_screen_chars] = 0;
  init_cursor(&screen_cursor);

  Serial.println("ESP32 Flipdot display clock");

  // disable wifi spam
  esp_log_level_set("wifi", ESP_LOG_NONE);

  // init wifi, connects in the background
  wifi_manager_init();
  co2_alert_init();
  data_log_init();
  ap_portal_init();
  clock_name_init();
  ap_portal_on_download(show_download);
  ap_portal_on_update(show_update);
  ap_portal_on_buttons(press_from_page, play_from_page, buttons_for_page);
  test_page_init(state_for_test, run_clock_test);

  // init gps
  GPS_UART.begin(GPS_BAUD_RATE, SERIAL_8N1, RXD2, TXD2);
  GPS_UART.onReceive(on_gps_uart_rx);

  Serial.println("[Serial] init success.");

  // init time
  time_zone_init();

  sntp_set_time_sync_notification_cb(on_ntp_sync);
  time_server_init();

  // Init i2c bus for oled and scd30
  init_wire();
  // startup animation, also tests the screen
  Serial.println("[Startup animation] begin");
  play_animation(Animation::INVADER, startup_may_continue);
  Serial.println("[Startup animation] end");
}

// Finds out that a button is being held. The levels are the same as in get_pressed_button().
struct HoldDetector {
  const int level_min;
  const int level_max;
  // a broken button that looks pressed all the time must not trigger this
  bool armed = false;
  bool held = false;
  unsigned long held_since_ms = 0;
  unsigned long last_seen_ms = 0;

  // Returns true once per press
  bool poll(int level) {
    unsigned long now = millis();
    if (level < level_min || level >= level_max) {
      // ignore single noisy readings
      if (!held || now - last_seen_ms > 300) {
        held = false;
        armed = true;
      }
      return false;
    }

    last_seen_ms = now;
    if (!held) {
      held = true;
      held_since_ms = now;
    } else if (armed && now - held_since_ms >= AP_BUTTON_HOLD_MS) {
      armed = false;
      return true;
    }
    return false;
  }
};

// Holding the CO2 button opens the network for WiFi setup from a phone,
// holding the RH% button opens the one with the saved readings
void poll_setup_button() {
  static HoldDetector co2_button = {2700, 3200};
  static HoldDetector humidity_button = {2000, 2700};

  int level = analogRead(DISPLAY_CONTROL_PIN);
  if (co2_button.poll(level)) {
    ap_portal_start();
    if (ap_portal_is_active()) {
      setup_message = MESSAGE_WIFI;
      network_opened_by_button = true;
      show_address(WiFi.softAPIP());
    }
  }
  if (humidity_button.poll(level) && (scd30_data_valid || data_log_count() > 0)) {
    ap_portal_start_data();
    if (ap_portal_data_is_active()) {
      setup_message = MESSAGE_DATA;
      network_opened_by_button = true;
      show_address(WiFi.softAPIP());
    }
  }
}

// The OLED is off most of the time, because it burns in
bool oled_awake = true;
unsigned long oled_awake_since_ms = 0;
void wake_oled() {
  oled_awake = true;
  oled_awake_since_ms = millis();
}

// After a successful setup show the new IP address, not the instructions
bool oled_shows_setup() {
  return ap_portal_is_active() && wifi_trial_state() != TRIAL_OK;
}

bool oled_wanted() {
  if (oled_awake && millis() - oled_awake_since_ms >= OLED_ON_MS) oled_awake = false;
  return oled_awake || oled_shows_setup() || ap_portal_data_is_active();
}

// "WIFI" while the user is setting up the WiFi, with a check mark when it works.
// A network that opened by itself does not hide the time and the readings
// until a phone connects to it.
void poll_setup_message() {
  static bool had_clients = false;
  static bool button_was_pressed = false;
  static WifiTrialState last_state = TRIAL_NONE;
  static unsigned long ok_since_ms = 0;

  WifiTrialState state = wifi_trial_state();
  bool has_clients = ap_portal_has_clients();
  int button_level = analogRead(DISPLAY_CONTROL_PIN);
  bool button_pressed = button_level < 3200;

  // a short press goes back to the normal screens
  if (button_pressed && !button_was_pressed) {
    setup_message = MESSAGE_NONE;
    download_on_screen = false;
    animation = Animation::NONE;
    screen_test = SCREEN_TEST_NONE;
    last_press = button_of_level(button_level);
    last_press_level = button_level;
    wake_oled();
    // the TIME button hides the CO2 alert, but only if the user can see it
    if (alert_on_screen && get_pressed_button() == TIME) co2_alert_dismiss();
  }

  if (has_clients && !had_clients && state != TRIAL_OK) setup_message = MESSAGE_WIFI;

  if (state != last_state) {
    if (state == TRIAL_RUNNING) {
      setup_message = MESSAGE_WIFI;
      address_on_screen = false;
    } else if (state == TRIAL_OK) {
      setup_message = MESSAGE_OK;
      // holding the CO2 button has also selected the CO2 screen
      displayed_content = TIME;
      ok_since_ms = millis();
      address_on_screen = false;
      if (network_opened_by_button || !is_dark()) show_address(WiFi.localIP());
      wake_oled();
    }
  }

  // The first connection after power-up, later ones do not disturb
  static bool was_connected = false;
  static bool address_is_good = false;
  static IPAddress first_address;
  if (!was_connected && WiFi.isConnected()) {
    was_connected = true;
    first_address = WiFi.localIP();
    if (state == TRIAL_NONE && setup_message == MESSAGE_NONE && !is_dark()) {
      setup_message = MESSAGE_OK;
      ok_since_ms = millis();
      show_address(WiFi.localIP());
    }
  }

  // The first address did not work and the clock got another one
  if (was_connected && !address_is_good && ntp_synced && WiFi.isConnected()) {
    address_is_good = true;
    bool free_screen = setup_message == MESSAGE_NONE || (setup_message == MESSAGE_OK && address_on_screen);
    if (state == TRIAL_NONE && free_screen && !is_dark() && WiFi.localIP() != first_address) {
      setup_message = MESSAGE_OK;
      ok_since_ms = millis();
      show_address(WiFi.localIP());
    }
  }

  // Let the user see the time that was just set. The CO2 alert needs this too:
  // it works with the time, and holding the CO2 button has selected CO2.
  if (ap_portal_take_back_to_time()) {
    // "Got it" on the phone does not cut the address short
    if (setup_message != MESSAGE_OK || !address_on_screen) setup_message = MESSAGE_NONE;
    displayed_content = TIME;
  }

  if (address_step() == 5) {
    address_on_screen = false;
    if (setup_message == MESSAGE_OK) setup_message = MESSAGE_NONE;
  }
  if (setup_message == MESSAGE_OK && !address_on_screen && millis() - ok_since_ms >= SETUP_OK_MS)
    setup_message = MESSAGE_NONE;
  if (setup_message == MESSAGE_WIFI && !ap_portal_is_active() && state != TRIAL_RUNNING)
    setup_message = MESSAGE_NONE;

  if (setup_message == MESSAGE_DATA && !ap_portal_data_is_active()) {
    setup_message = MESSAGE_NONE;
    // holding the RH% button has also selected the RH% screen
    displayed_content = TIME;
  }

  if (setup_message == MESSAGE_NONE) address_on_screen = false;
  if (!ap_portal_is_active() && !ap_portal_data_is_active()) network_opened_by_button = false;

  had_clients = has_clients;
  button_was_pressed = button_pressed;
  last_state = state;
}

// Quick, non-blocking work that has to be done often
// Connected, but no time comes: maybe the address is from a router without
// internet, so refuse that router and ask for an address from another one
void poll_time_from_wifi() {
  static bool was_connected = false;
  static bool was_synced = false;
  static unsigned long waiting_since_ms = 0;
  static int tries = 0;
  static uint32_t only_server = 0; // there is no other one in this network

  bool connected = WiFi.isConnected();
  if (!connected) ntp_synced = false;
  if (ntp_synced) tries = 0;
  if (ntp_synced && !was_synced) dhcp_filter_save();
  was_synced = ntp_synced;

  bool in_use = ap_portal_is_active() || ap_portal_data_is_active() || ap_portal_home_in_use();
  // in the network, but still without an address
  bool no_address = !connected && WiFi.STA.connected() && dhcp_filter_refused() != 0;
  if (connected != was_connected || ntp_synced || in_use || (!connected && !no_address)) waiting_since_ms = millis();
  was_connected = connected;

  unsigned long wait_ms = tries < TIME_RETRY_COUNT ? TIME_RETRY_MS : TIME_RETRY_SLOW_MS;
  if (no_address) wait_ms = ADDRESS_WAIT_MS;
  if (millis() - waiting_since_ms < wait_ms) return;
  waiting_since_ms = millis();

  uint32_t server = dhcp_filter_last_server();
  if (server == 0) server = (uint32_t)WiFi.gatewayIP();
  if (!wifi_manager_reconnect()) return;
  if (no_address) {
    only_server = dhcp_filter_refused();
    dhcp_filter_refuse(0);
    message("[WiFi] No other router gives an address, taking the previous one.");
    return;
  }
  if (tries < TIME_RETRY_COUNT) tries += 1;
  if (server != only_server) dhcp_filter_refuse(server);
  message("[WiFi] No time from this network, refused router: " + IPAddress(dhcp_filter_refused()).toString());
}

// GPS reports every second, a few lost reports do not matter
bool gps_works() {
  unsigned long last = gps_time_ms;
  return last != 0 && millis() - last < 5000;
}

// Messages about what has changed, for the test page
void note_changes() {
  static bool had_internet_time = false;
  if (ntp_synced && !had_internet_time) message("[Time] Received from the internet.");
  had_internet_time = ntp_synced;

  // a weak signal comes and goes, so it is lost only after a minute without it
  static bool had_gps = false;
  static unsigned long last_gps_ms = 0;
  if (gps_works()) {
    last_gps_ms = millis();
    if (!had_gps) message("[GPS] Signal found.");
    had_gps = true;
  } else if (had_gps && millis() - last_gps_ms >= 60000) {
    message("[GPS] Signal lost.");
    had_gps = false;
  }

  static bool had_sensor = false;
  if (scd30_data_valid != had_sensor) message(scd30_data_valid ? "[SCD30] Gives readings." : "[SCD30] Error: no readings.");
  had_sensor = scd30_data_valid;

  static bool had_alert = false;
  bool alert = co2_alert_is_active();
  if (alert && !had_alert) message("[CO2] Alert, now " + String((int)co2) + " ppm.");
  if (!alert && had_alert) message("[CO2] The alert is over or hidden.");
  had_alert = alert;
}

// All pixels of the small display are on
bool oled_test = false;
unsigned long oled_test_since_ms = 0;

void poll_tests() {
  if (screen_test != SCREEN_TEST_NONE && (test_step() < 0 || screen_is_busy())) screen_test = SCREEN_TEST_NONE;
  if (oled_test && millis() - oled_test_since_ms >= TEST_OLED_MS) {
    oled_test = false;
    oled_all_pixels(false);
  }
}

// From the test page. The tests of the matrix work in the dark too.
bool run_clock_test(ClockTest test) {
  switch (test) {
    case TEST_DOTS:
    case TEST_ALERT:
      if (screen_is_busy()) return false;
      animation = Animation::NONE;
      screen_test = test == TEST_DOTS ? SCREEN_TEST_DOTS : SCREEN_TEST_ALERT;
      screen_test_since_ms = millis();
      return true;
    case TEST_OLED:
      wake_oled();
      oled_all_pixels(true);
      oled_test = true;
      oled_test_since_ms = millis();
      return true;
    case TEST_RESTART:
      ESP.restart();
      return true;
    case TEST_FREEZE:
      // without watchdog_feed()
      while (true) delay(1000);
  }
  return false;
}

TestState state_for_test() {
  int level = analogRead(DISPLAY_CONTROL_PIN);
  unsigned long sync_ms = ntp_sync_ms;
  return {scd30_data_valid, co2, temperature, humidity, is_dark(), analogRead(PHOTODIODE), level, button_of_level(level),
          last_press, last_press_level, sync_ms == 0 ? -1L : (long)((millis() - sync_ms) / 1000)};
}

void poll_background() {
  watchdog_feed();
  note_changes();
  poll_tests();
  wifi_manager_poll_serial();
  if (wifi_manager_update()) time_server_restart();
  poll_time_from_wifi();
  poll_setup_message();
  poll_setup_button();
  ap_portal_update();
}

// Like a short press of a button of the clock, but the messages about the
// networks stay: somebody may be standing there and setting up the WiFi
void press_from_page(int button) {
  download_on_screen = false;
  animation = Animation::NONE;
  screen_test = SCREEN_TEST_NONE;
  if (alert_on_screen && button == TIME) co2_alert_dismiss();
  displayed_content = (DisplayedContent)button;
}

void play_from_page(int number) {
  // turning the dots is loud, so the matrix is quiet in the dark
  if (screen_is_busy() || is_dark()) return;
  screen_test = SCREEN_TEST_NONE;
  animation = (Animation)number;
}

ClockButtons buttons_for_page() {
  return {displayed_content, (int)animation, is_dark(), screen_is_busy(), gps_works()};
}

// The clock works normally during an animation, and any button breaks it off
Animation played_animation = Animation::NONE;
bool animation_may_continue() {
  poll_background();
  displayed_content = get_pressed_button();
  if (screen_is_busy()) animation = Animation::NONE;
  return animation == played_animation;
}

void play_wanted_animation() {
  while (animation != Animation::NONE) {
    alert_on_screen = false;
    alert_picture_on_screen = false;
    played_animation = animation;
    play_animation(played_animation, animation_may_continue);
    // unless another one was started in the meantime
    if (animation == played_animation) animation = Animation::NONE;
  }
}

void resolve_time_data() {
  poll_background();

  if (!WiFi.isConnected()) ntp_synced = false;

  if (ntp_synced) time_source = NTP;
  else if (gps_got_fix) time_source = GPS;
  else time_source = LOCAL;

  // NTP and GPS handling code sets the localtime, so getLocalTime is accurate.
  // Don't wait: without any time source this has to return right away.
  got_time_at_all = getLocalTime(&timeinfo, 0);
}

// Without a known time show the sensor readings one after another,
// each for 10 seconds: 5 s of label, then 5 s of value.
DisplayedContent get_content_to_show() {
  if (displayed_content != TIME || got_time_at_all) return displayed_content;

  switch (((timeinfo.tm_sec + 5) / 10) % 3) {
    case 0: return TEMPERATURE;
    case 1: return HUMIDITY;
    default: return CO2;
  }
}

void print_help() {
  slogln(">>> Type `config` to configure WiFi");
  slogln("    Then type in: wifi SSID, enter, wifi Password, enter");
  slogln(">>> Or hold the CO2 button for 5 seconds to configure WiFi from a phone");
  slogln(">>> Hold the RH% button for 5 seconds to see the saved readings on a phone");
}

void write_time_text() {
  snprintf(screen_chars, sizeof(screen_chars), "%d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
}

const char *const NO_READING = "---";

// Sensor value, or dashes if there is no sensor
void write_reading(float value, const char *unit) {
  if (scd30_data_valid)
    snprintf(screen_chars, sizeof(screen_chars), "%d%s", (int)value, unit);
  else
    strcpy(screen_chars, NO_READING);
}

void write_co2_reading() {
  // five digits do not fit and would be cut to a wrong value
  write_reading(co2 > 9999 ? 9999 : co2, "");
}

// An arrow pointing into a tray, like on the download button of the page. Shown
// while the network with the saved readings is open.
// For an update of the program the arrow points up.
void draw_download_icon(bool up = false) {
  static const char *const down_picture[SCREEN_H] = {
    "......#......",
    "......#......",
    "......#......",
    "....#####....",
    ".....###.....",
    "#.....#.....#",
    "#...........#",
    "#...........#",
    "#############",
  };
  static const char *const up_picture[SCREEN_H] = {
    "......#......",
    ".....###.....",
    "....#####....",
    "......#......",
    "......#......",
    "#.....#.....#",
    "#...........#",
    "#...........#",
    "#############",
  };
  const char *const *picture = up ? up_picture : down_picture;
  const int left = 7;

  clear_screen(&screen_cursor);
  set_mask(&screen_cursor, 1);
  for (int y = 0; y < SCREEN_H; y += 1) {
    for (int x = 0; picture[y][x] != 0; x += 1) {
      if (picture[y][x] == '#') screen_cursor.scr[y * SCREEN_W + left + x] = 1;
    }
  }
}

// The number has been on the matrix long enough
bool download_is_old() {
  return download_on_screen && millis() - download_progress_ms >= DOWNLOAD_DONE_MS;
}

void draw_download() {
  if (!download_on_screen || download_percent != 100) {
    draw_download_icon();
    return;
  }
  put_centered(&screen_cursor, "100/"); // the slash is drawn as a percent sign
  set_mask(&screen_cursor, 1);
}

// Called during the download, the main loop waits then. The number changes
// every 10%, because every change turns dots and makes noise.
void show_progress(int percent, bool up) {
  bool starting = percent == 0;
  percent = percent / 10 * 10;
  if (starting) {
    // In the home network this replaces the normal screen, but not in the dark,
    // when the matrix is quiet
    download_on_screen = setup_message == MESSAGE_DATA || (setup_message == MESSAGE_NONE && !is_dark());
  } else if (percent <= download_percent) {
    return;
  }
  download_percent = percent;
  download_progress_ms = millis();
  if (!download_on_screen) return;

  screen_test = SCREEN_TEST_NONE;
  address_on_screen = false;
  // the picture of the alert is no longer there to blink
  alert_on_screen = false;
  alert_picture_on_screen = false;
  if (percent == 0) {
    draw_download_icon(up);
  } else {
    snprintf(screen_chars, sizeof(screen_chars), "%d/", percent);
    put_centered(&screen_cursor, screen_chars);
    set_mask(&screen_cursor, 1);
  }
  flipdot_write_screen(&screen_cursor, false);
}

void show_download(int percent) { show_progress(percent, false); }
void show_update(int percent) { show_progress(percent, true); }

void update_screen() {
  if (!wifi_is_configured()) { slogln("WiFi not configured. Type `config`."); }

  slog("Current time source: ");
  if (time_source == GPS) slog("GPS\n");
  else if (time_source == NTP) slog("NTP\n");
  else if (time_source == LOCAL) slog("Device local time\n");

  slog("Got GPS fix?: ");
  slogln(gps_got_fix == true);

  bool show_moon = false;

  if (download_is_old()) download_on_screen = false;
  alert_on_screen = false;
  alert_picture_on_screen = false;

  drawn_address_step = address_step();
  drawn_test_step = test_step();
  if (drawn_address_step >= 1 && drawn_address_step <= 4) {
    // a dot means that more numbers follow
    snprintf(screen_chars, sizeof(screen_chars), drawn_address_step < 4 ? "%d." : "%d", address[drawn_address_step - 1]);
  } else if (setup_message == MESSAGE_WIFI) {
    strcpy(screen_chars, "WIFI");
  } else if (setup_message == MESSAGE_OK) {
    strcpy(screen_chars, "WIFIv"); // v is the check mark
  } else if (setup_message == MESSAGE_DATA || (download_on_screen && download_percent == 100)) {
    draw_download();
    print_screen(&screen_cursor);
    return;
  } else if (drawn_test_step >= 0 && screen_test == SCREEN_TEST_DOTS) {
    memset(screen_cursor.scr, drawn_test_step == 0 ? 1 : 0, SCREEN_SZ);
    set_mask(&screen_cursor, 1);
    print_screen(&screen_cursor);
    return;
  } else if (drawn_test_step >= 0) {
    if (drawn_test_step == 1) write_co2_reading();
    else if (drawn_test_step == 2 && got_time_at_all) write_time_text();
    else if (drawn_test_step == 2) write_reading(temperature, "C");
    else alert_picture_on_screen = true;
  } else if (is_dark()) {
    slog("Light too low to update screen.");
    show_moon = true;
  } else if (displayed_content == TIME && !got_time_at_all && co2_alert_is_active()) {
    // CO2 alert without a known time, 5 s each: picture, value, temperature, humidity.
    // The units are enough here, so the warning comes back sooner.
    alert_on_screen = true;
    switch (timeinfo.tm_sec % 20 / 5) {
      case 0: alert_picture_on_screen = true; break;
      case 1: write_co2_reading(); break;
      case 2: write_reading(temperature, "C"); break;
      default: write_reading(humidity, "%"); break;
    }
  } else {
    switch (get_content_to_show()) {
    case TIME: {
      // CO2 alert, 5 s each: picture, value, time
      alert_on_screen = co2_alert_is_active();
      int phase = (timeinfo.tm_sec % 15) / 5;
      if (alert_on_screen && phase == 0) {
        alert_picture_on_screen = true;
      } else if (alert_on_screen && phase == 1) {
        write_co2_reading();
      } else {
        write_time_text();
      }
      break;
    }
    case TEMPERATURE: {
      if (timeinfo.tm_sec % 10 < 5) {
        write_reading(temperature, "C");
      } else {
        strcpy(screen_chars, "Temp.");
      }
      break;
    }
    case HUMIDITY: {
      if (timeinfo.tm_sec % 10 < 5) {
        write_reading(humidity, "%");
      } else {
        strcpy(screen_chars, "Rh%"); // h is a thin H
      }
      break;
    }
    case CO2: {
      // 5 s each: label, value, time. Without a known time: value, label.
      int phase = (timeinfo.tm_sec % 15) / 5;
      bool show_value = got_time_at_all ? phase == 1 : timeinfo.tm_sec % 10 < 5;

      if (got_time_at_all && phase == 2) {
        write_time_text();
      } else if (show_value) {
        write_co2_reading();
      } else {
        strcpy(screen_chars, "CO2:");
      }
      break;
    }
    }
  }

  if (alert_picture_on_screen) {
    co2_alert_draw(true);
  } else {
    int ret;
    if (show_moon) {
      // the moon has its own place
      clear_screen(&screen_cursor);
      ret = put_string(&screen_cursor, " (Z");
    } else {
      ret = put_centered(&screen_cursor, screen_chars);
    }
    check_error(ret, "update_screen()");
  }

  set_mask(&screen_cursor, 1);
  print_screen(&screen_cursor);
}

// Call often while the picture of the CO2 alert is on the screen
void blink_alert(bool restart) {
  static bool visible = true;
  static unsigned long since_ms = 0;

  if (restart) {
    visible = true;
    since_ms = millis();
    return;
  }
  if (millis() - since_ms < (visible ? CO2_ALERT_BLINK_ON_MS : CO2_ALERT_BLINK_OFF_MS)) return;

  visible = !visible;
  co2_alert_draw(visible);
  flipdot_write_screen(&screen_cursor, false);
  since_ms = millis();
}



unsigned long loop_pause_time_ms = 0;
bool oled_is_on = true;

void loop() {

  // After power-up give WiFi and GPS a moment, then carry on without the time
  static bool booting = true;
  static const unsigned long boot_start_ms = millis();
  while (booting) {
    resolve_time_data();
    // the WiFi message and the address go first, AGH must not cover them
    booting = !got_time_at_all && !address_on_screen && millis() - boot_start_ms < BOOT_TIME_WAIT_MS;
    if (!booting) {
      if (address_on_screen) {
        // connected during the animation of AGH: show everything from the beginning
        show_address(address);
      }
      break;
    }

    // the startup animation has left AGH on the display, so hide it first
    int ret;
    ret = put_string_animation(&screen_cursor, " AGH", 200, true);
    check_error(ret, "agh_anim_1");
    resolve_time_data();

    ret = put_string_animation(&screen_cursor, " AGH", 200);
    check_error(ret, "agh_anim_2");
  }

  SetupMessage shown_message = setup_message;
  DisplayedContent shown_content = displayed_content;
  bool shown_alert = co2_alert_is_active();
  bool shown_download = download_on_screen;
  blink_alert(true);
  while (millis() < loop_pause_time_ms) {
    poll_background();

    // poll for screen change, first, so that a short press is not lost
    DisplayedContent new_content = get_pressed_button();
    if (new_content != shown_content) {
      displayed_content = new_content;
      break;
    }
    if (animation != Animation::NONE) break;

    if (setup_message != shown_message || oled_wanted() != oled_is_on) break;
    if (co2_alert_is_active() != shown_alert) break;
    if (address_step() != drawn_address_step) break;
    if (test_step() != drawn_test_step) break;
    if (download_on_screen != shown_download || download_is_old()) break;

    if (alert_picture_on_screen) blink_alert(false);
    delay(50);
  }

  play_wanted_animation();
  resolve_time_data();

  // The sensor has new data every 2 s, keep the last reading in between
  static bool got_reading = false;
  static unsigned long last_reading_ms = 0;
  bool new_reading = poll_scd30_data(co2, temperature, humidity);
  if (new_reading) {
    got_reading = true;
    last_reading_ms = millis();
  }
  scd30_data_valid = got_reading && millis() - last_reading_ms < SCD30_TIMEOUT_MS;

  co2_alert_update(scd30_data_valid, co2);
  if (new_reading) data_log_add_reading(co2, temperature, humidity);
  data_log_update();

  if (new_reading) {
    slogln(co2);
    slogln(temperature);
    slogln(humidity);
  } else {
    slogln("SCD30 data not ready");
  }

  update_screen();
  bool oled_on = oled_wanted();
  if (oled_on != oled_is_on) {
    oled_set_power(oled_on);
    oled_is_on = oled_on;
  }
  if (oled_on && ap_portal_data_is_active()) update_oled_setup(true, ap_portal_network_name());
  else if (oled_on && oled_shows_setup()) update_oled_setup(false, ap_portal_network_name());
  else if (oled_on) update_oled(got_time_at_all, gps_got_fix, time_source, WiFi.localIP(), scd30_data_valid ? co2 : NAN);
  print_help();

  // reset GPS fix state to detect lost signal.
  // GPS reports every second, so leave it time when the loop runs early.
  static unsigned long last_fix_reset_ms = 0;
  if (millis() - last_fix_reset_ms >= 3000) {
    gps_got_fix = false;
    last_fix_reset_ms = millis();
  }
  loop_pause_time_ms = millis() + min( (5 - timeinfo.tm_sec % 5) * 1000, (int)5*1000);
}

void on_gps_uart_rx() {
  static char gps_cmd_buf[1024];
  size_t n = GPS_UART.readBytesUntil('\n', gps_cmd_buf, sizeof(gps_cmd_buf) - 1);
  gps_cmd_buf[n] = 0;
  if (n == 0) return;
  gps_count_line(gps_cmd_buf);

  GPSTimeUpdateData gps_data = parse_gps_message(gps_cmd_buf);
  if (gps_data.is_time == false) return;

  gps_got_fix = gps_data.got_fix;
  bool has_time = gps_data.got_fix && gps_data.time_data_valid;
  if (has_time) gps_time_s = my_timegm(&gps_data.utc_timeinfo);
  gps_time_ms = has_time ? millis() : 0;

  // ignore - wifi is better
  if (time_source == NTP) return;

  // no time data available
  if (gps_data.time_data_valid == false) {
    slogln("[GPS] Data invalid!");
    return;
  }

  if (gps_got_fix == false) return;

  // update local time
  // TODO: Handle error?
  struct timeval tv;
  tv.tv_sec = gps_time_s;
  tv.tv_usec = 0;
  settimeofday(&tv, NULL);
}
