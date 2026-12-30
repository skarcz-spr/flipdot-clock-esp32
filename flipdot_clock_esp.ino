#include <Wire.h>
#include <ctime>
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <WiFi.h>
#include <Arduino.h>
#include "esp_log.h"
#include <time.h>

#define SCREEN_H 9
#define SCREEN_W 28

#include "util.h"

#include "time_data.hpp"
#include "clock_display.hpp"
#include "gps_interface.hpp"
#include "scd30_interface.hpp"
#include "oled_display.hpp"
#include "flipdot_interface.hpp"
#include "config.hpp"
#include "wifi_manager.hpp"
#include "ap_portal.hpp"

const char *ntpServer = NTP_SERVER;

const char *timezone_code_CET = TIMEZONE;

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

DisplayedContent get_pressed_button() {
  const int volt_0 = 0;      // 0
  const int volt_0_55 = 350; // 1800
  const int volt_1_1 = 2000; // 2259
  const int volt_2_2 = 2700; // 2910
  const int volt_2_8 = 3200;

  int level = analogRead(DISPLAY_CONTROL_PIN);

  if (volt_0 <= level && level < volt_0_55) {
    return TIME;
  } else if (volt_0_55 <= level && level < volt_1_1) { // 0,55-1,1V - button 1
    return TEMPERATURE;
  } else if (volt_1_1 <= level && level < volt_2_2) { // 1,1-2,2V - button 2
    return HUMIDITY;
  } else if (volt_2_2 <= level && level < volt_2_8) { // 2,2-2,8V - button 3
    return CO2;
  } else {
    // keep the same
    return displayed_content;
  }
}

void on_gps_uart_rx();

// Set by the SNTP client when it receives the time
volatile bool ntp_synced = false;
void on_ntp_sync(struct timeval *tv) {
  ntp_synced = true;
}

void init_wire() {

  // init oled
  if (!try_init_oled(Wire)) {
    Serial.println("[OLED] init failed.");
  } else {
    Serial.println("[OLED] init success");
  }

  // init scd30
  scd30_init_success = try_init_scd30_sensor(Wire1);
  if (scd30_init_success == false) {
    Serial.println("[SCD30] init failed.");
  } else {
    Serial.println("[SCD30] init success.");
  }
}

void setup() {
  Serial.begin(115200);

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

  // init gps
  GPS_UART.begin(GPS_BAUD_RATE, SERIAL_8N1, RXD2, TXD2);
  GPS_UART.onReceive(on_gps_uart_rx);

  Serial.println("[Serial] init success.");

  // init time
  setenv("TZ", timezone_code_CET, 1);
  tzset();

  sntp_setoperatingmode(SNTP_OPMODE_POLL);
  sntp_setservername(0, ntpServer);
  sntp_set_time_sync_notification_cb(on_ntp_sync);
  sntp_init();

  // Init i2c bus for oled and scd30
  init_wire();
  // test screen
  Serial.println("[Screen test] begin");
  for (int i = 0; i < 3; i += 1) {
    if (check_error(put_string_animation(&screen_cursor, "||||||||||||||||||||||||||||", 30), "setup_1")) for(;;);
    delay(100);
    if (check_error(put_string_animation(&screen_cursor, "||||||||||||||||||||||||||||", 30, true), "setup_2")) for(;;);
  }
  Serial.println("[Screen test] end");
}

// Holding the CO2 button opens the network for WiFi setup from a phone
void poll_setup_button() {
  // a broken button that looks pressed all the time must not trigger this
  static bool armed = false;
  static bool held = false;
  static unsigned long held_since_ms = 0;
  static unsigned long last_seen_ms = 0;

  // same range as CO2 in get_pressed_button()
  int level = analogRead(DISPLAY_CONTROL_PIN);
  bool pressed = 2700 <= level && level < 3200;
  unsigned long now = millis();

  if (!pressed) {
    // ignore single noisy readings
    if (!held || now - last_seen_ms > 300) {
      held = false;
      armed = true;
    }
    return;
  }

  last_seen_ms = now;
  if (!held) {
    held = true;
    held_since_ms = now;
  } else if (armed && now - held_since_ms >= AP_BUTTON_HOLD_MS) {
    armed = false; // once per press
    ap_portal_start();
  }
}

// Quick, non-blocking work that has to be done often
void poll_background() {
  wifi_manager_poll_serial();
  if (wifi_manager_update()) sntp_restart();
  poll_setup_button();
  ap_portal_update();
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
}

void write_time_text() {
  if (timeinfo.tm_hour / 10 == 0) {
    screen_chars[0] = '_';
  } else {
    screen_chars[0] = '0' + (timeinfo.tm_hour / 10);
  }
  screen_chars[1] = '0' + (timeinfo.tm_hour % 10);
  screen_chars[2] = ':';
  screen_chars[3] = '0' + (timeinfo.tm_min / 10);
  screen_chars[4] = '0' + (timeinfo.tm_min % 10);
  screen_chars[5] = 0;
}

void update_screen() {
  if (!wifi_is_configured()) { slogln("WiFi not configured. Type `config`."); }

  slog("Current time source: ");
  if (time_source == GPS) slog("GPS\n");
  else if (time_source == NTP) slog("NTP\n");
  else if (time_source == LOCAL) slog("Device local time\n");

  slog("Got GPS fix?: ");
  slogln(gps_got_fix == true);

  int light_level = analogRead(PHOTODIODE);

  if (light_level > 2000) { // 2.5V is high level. More than 2000 should be ok.
    slog("Light too low to update screen.");
    screen_chars[0] = ' ';
    screen_chars[1] = '(';
    screen_chars[2] = 'Z';
    screen_chars[3] = 0;
  } else {
    switch (get_content_to_show()) {
    case TIME: {
      write_time_text();
      break;
    }
    case TEMPERATURE: {
      if (timeinfo.tm_sec % 10 < 5 && scd30_data_valid) {
        screen_chars[0] = '\'';
        screen_chars[1] = '\'';
        screen_chars[2] = '\'';
        screen_chars[3] = '\'';
        screen_chars[4] = '\'';
        itoa((int)temperature, screen_chars+5, 10);
        size_t n = strlen(screen_chars);
        // assume `temperature` isn't longer than 5 chars
        screen_chars[n] = 'C';
        screen_chars[n+1] = 0;
      } else {
        screen_chars[0] = 'T';
        screen_chars[1] = 'e';
        screen_chars[2] = 'm';
        screen_chars[3] = 'p';
        screen_chars[4] = '.';
        screen_chars[5] = 0;
      }
      break;
    }
    case HUMIDITY: {
      if (timeinfo.tm_sec % 10 < 5 && scd30_data_valid) {
        screen_chars[0] = '\'';
        screen_chars[1] = '\'';
        screen_chars[2] = '\'';
        screen_chars[3] = '\'';
        screen_chars[4] = '\'';
        itoa((int)humidity, screen_chars+5, 10);
        size_t n = strlen(screen_chars);
        screen_chars[n] = '%';
        screen_chars[n+1] = 0;
      } else {
        screen_chars[0] = '\'';
        screen_chars[1] = '\'';
        screen_chars[2] = '\'';
        screen_chars[3] = '\'';
        screen_chars[4] = '\'';
        screen_chars[5] = 'R';
        screen_chars[6] = 'H';
        screen_chars[7] = '%';
        screen_chars[8] = 0;
      }
      break;
    }
    case CO2: {
      // 5 s each: label, value, time. Without a known time: value, label.
      int phase = (timeinfo.tm_sec % 15) / 5;
      bool show_value = got_time_at_all ? phase == 1 : timeinfo.tm_sec % 10 < 5;

      if (got_time_at_all && phase == 2) {
        write_time_text();
      } else if (show_value && scd30_data_valid) {
        screen_chars[0] = '\'';
        screen_chars[1] = '\'';
        screen_chars[2] = '\'';
        itoa((int)co2, screen_chars+3, 10);
      } else {
        screen_chars[0] = '\'';
        screen_chars[1] = '\'';
        screen_chars[2] = '\'';
        screen_chars[3] = '\'';
        screen_chars[4] = '\'';
        screen_chars[5] = 'C';
        screen_chars[6] = 'O';
        screen_chars[7] = '2';
        screen_chars[8] = ':';
        screen_chars[9] = 0;
      }
      break;
    }
    }
  }

  clear_screen(&screen_cursor);

  int ret = put_string(&screen_cursor, screen_chars);
  check_error(ret, "update_screen()");

  set_mask(&screen_cursor, 1);
  print_screen(&screen_cursor);
}



unsigned long loop_pause_time_ms = 0;

void loop() {

  // After power-up give WiFi and GPS a moment, then carry on without the time
  static bool booting = true;
  static const unsigned long boot_start_ms = millis();
  while (booting) {
    int ret;
    ret = put_string_animation(&screen_cursor, " AGH", 200);
    check_error(ret, "agh_anim_1");
    resolve_time_data();

    ret = put_string_animation(&screen_cursor, " AGH", 200, true);
    check_error(ret, "agh_anim_2");
    resolve_time_data();

    booting = !got_time_at_all && millis() - boot_start_ms < BOOT_TIME_WAIT_MS;
  }

  while (millis() < loop_pause_time_ms) {
    poll_background();

    // poll for screen change
    DisplayedContent new_content = get_pressed_button();
    if (new_content != displayed_content) {
      displayed_content = new_content;
      break;
    }

    delay(50);
  }

  resolve_time_data();
  scd30_data_valid = poll_scd30_data(co2, temperature, humidity);
  if (scd30_data_valid) {
    slogln(co2);
    slogln(temperature);
    slogln(humidity);
  } else {
    slogln("SCD30 data not ready");
  }

  update_screen();
  if (ap_portal_is_active()) update_oled_setup();
  else update_oled(got_time_at_all, gps_got_fix, time_source, WiFi.localIP(), co2);
  print_help();

  // reset GPS fix state to detect lost signal.
  gps_got_fix = false;
  loop_pause_time_ms = millis() + min( (5 - timeinfo.tm_sec % 5) * 1000, (int)5*1000);
}

void on_gps_uart_rx() {
  static char gps_cmd_buf[1024];
  size_t n = GPS_UART.readBytesUntil('\n', gps_cmd_buf, 1024);
  gps_cmd_buf[n] = 0;
  if (n == 0) return;

  GPSTimeUpdateData gps_data = parse_gps_message(gps_cmd_buf, n+1);
  if (gps_data.is_gpzda == false) return;

  gps_got_fix = gps_data.got_fix;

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
  tv.tv_sec = my_timegm(&gps_data.utc_timeinfo);
  tv.tv_usec = 0;
  settimeofday(&tv, NULL);
}
