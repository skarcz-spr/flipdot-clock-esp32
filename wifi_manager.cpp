#include "wifi_manager.hpp"

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>

#include "config.hpp"
#include "util.h"

enum ConfigState : unsigned char {
  NONE,
  SSID,
  PASSWD,
  TESTING, // new credentials are being tried out
};
static ConfigState config_state = NONE;

// credentials known to be good (saved in flash)
static String saved_ssid;
static String saved_password;
// credentials typed over serial, not saved until they work
static String new_ssid;
static String new_password;

static unsigned long attempt_start_ms = 0;
static bool was_connected = false;

// Keep the serial port quiet while the user is typing
bool show_log() {
  return config_state == NONE;
}

bool wifi_is_configured() {
  return !saved_ssid.isEmpty();
}

static void start_connecting(const String &ssid, const String &password) {
  // Wait for the old connection to drop, so it can't be mistaken for the new one
  WiFi.disconnect(false, false, 1000);
  was_connected = false;
  if (password.isEmpty()) WiFi.begin(ssid.c_str());
  else WiFi.begin(ssid.c_str(), password.c_str());
  attempt_start_ms = millis();
}

static void save_credentials() {
  saved_ssid = new_ssid;
  saved_password = new_password;

  Preferences preferences;
  preferences.begin("esp-clock", false);
  preferences.putString(SSID_PREF, saved_ssid);
  preferences.putString(PASS_PREF, saved_password);
  preferences.end();
}

static void ask_ssid() {
  config_state = SSID;
  Serial.println("Enter wifi SSID (name), or `cancel`:");
}

static void ask_password() {
  config_state = PASSWD;
  Serial.println("Enter wifi password (empty = open network), or `cancel`:");
}

void wifi_manager_init() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  saved_ssid = preferences.getString(SSID_PREF);
  saved_password = preferences.getString(PASS_PREF);
  preferences.end();

  WiFi.mode(WIFI_STA);
  if (wifi_is_configured()) start_connecting(saved_ssid, saved_password);
}

bool wifi_manager_update() {
  bool connected = WiFi.isConnected();

  if (config_state == TESTING) {
    if (connected) {
      save_credentials();
      config_state = NONE;
      Serial.println("[WiFi] Connected. New settings saved.");
    } else if (millis() - attempt_start_ms >= WIFI_TEST_TIMEOUT_MS) {
      bool not_found = WiFi.status() == WL_NO_SSID_AVAIL;
      Serial.println(not_found
        ? "[WiFi] Network not found. Settings NOT changed, try again."
        : "[WiFi] Could not connect, check the password. Settings NOT changed, try again.");
      // go back to the old network while the user corrects the mistake
      if (wifi_is_configured()) start_connecting(saved_ssid, saved_password);
      else WiFi.disconnect();
      if (not_found) ask_ssid();
      else ask_password();
      return false;
    }
  } else if (!connected && wifi_is_configured() &&
             millis() - attempt_start_ms >= WIFI_RETRY_INTERVAL_MS) {
    slogln("[WiFi] Not connected, retrying.");
    start_connecting(saved_ssid, saved_password);
    return false;
  }

  bool just_connected = connected && !was_connected;
  was_connected = connected;
  if (just_connected) {
    slog("[WiFi] Local IP: ");
    slogln(WiFi.localIP());
  }
  return just_connected;
}

static void handle_line(const String &line) {
  String command = line;
  command.trim();

  if ((config_state == SSID || config_state == PASSWD) && command == "cancel") {
    config_state = NONE;
    Serial.println("Cancelled. Settings not changed.");
    return;
  }

  switch (config_state) {
    case NONE:
      if (command.startsWith("config")) ask_ssid();
      else Serial.println("Type `config` to configure wifi.");
      break;
    case SSID:
      if (command.isEmpty()) {
        ask_ssid();
      } else {
        new_ssid = command;
        ask_password();
      }
      break;
    case PASSWD:
      // WPA passwords have 8-63 characters (64 for a raw hex key)
      if (line.length() != 0 && (line.length() < 8 || line.length() > 64)) {
        Serial.println("Password must have at least 8 and at most 64 characters.");
        ask_password();
        break;
      }
      // not trimmed: spaces can be a part of the password
      new_password = line;
      config_state = TESTING;
      Serial.println("[WiFi] Trying to connect, please wait...");
      start_connecting(new_ssid, new_password);
      break;
    case TESTING:
      Serial.println("[WiFi] Still trying to connect, please wait...");
      break;
  }
}

void wifi_manager_poll_serial() {
  static String line;
  static char last_char = 0;

  while (Serial.available()) {
    char c = Serial.read();
    bool crlf = c == '\n' && last_char == '\r';
    last_char = c;
    if (crlf) continue;

    if (c == '\n' || c == '\r') {
      String finished = line;
      line = "";
      handle_line(finished);
    } else if (c == '\b' || c == 127) {
      if (line.length() > 0) line.remove(line.length() - 1);
    } else if (line.length() < 128) {
      line += c;
    }
  }
}
