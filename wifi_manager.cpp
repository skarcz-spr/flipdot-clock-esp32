#include "dhcp_filter.hpp"
#include "wifi_manager.hpp"

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <mbedtls/md.h>

#include "ap_portal.hpp"
#include "config.hpp"
#include "messages.hpp"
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
static int n_connections = 0;

static WifiTrialState trial_state = TRIAL_NONE;
static bool trial_from_portal = false;
// requested, but not started yet
static bool trial_pending = false;
static unsigned long trial_request_ms = 0;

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

WifiTrialState wifi_trial_state() { return trial_state; }
const String &wifi_saved_ssid() { return saved_ssid; }
const String &wifi_trial_ssid() { return new_ssid; }

void wifi_trial_reset() {
  if (trial_state == TRIAL_RUNNING) return;
  trial_state = TRIAL_NONE;
  if (config_state == NONE) new_ssid = "";
}

int wifi_connections() { return n_connections; }

bool wifi_has_password() { return !saved_password.isEmpty(); }

bool wifi_password_proves(const String &message, const String &code) {
  uint8_t mac[32];
  if (!wifi_has_password() || code.length() != 64) return false;
  if (mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), (const uint8_t *)saved_password.c_str(), saved_password.length(),
                      (const uint8_t *)message.c_str(), message.length(), mac) != 0) return false;
  char text[65];
  for (int i = 0; i < 32; i += 1) snprintf(text + 2 * i, 3, "%02x", mac[i]);
  // always the whole text, so that the time tells nothing
  int different = 0;
  for (int i = 0; i < 64; i += 1) different |= text[i] ^ code[i];
  return different == 0;
}

bool wifi_password_is_valid(const String &password) {
  // WPA passwords have 8-63 characters (64 for a raw hex key), none = open network
  return password.isEmpty() || (password.length() >= 8 && password.length() <= 64);
}

void wifi_start_trial(const String &ssid, const String &password, bool from_portal) {
  dhcp_filter_refuse(0); // it can be a different network
  new_ssid = ssid;
  new_password = password;
  config_state = TESTING;
  trial_state = TRIAL_RUNNING;
  trial_from_portal = from_portal;
  trial_pending = true;
  trial_request_ms = millis();
  message("[WiFi] Trying to connect, please wait...");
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

  dhcp_filter_init();
  WiFi.mode(WIFI_STA);
  if (wifi_is_configured()) start_connecting(saved_ssid, saved_password);
}

bool wifi_manager_reconnect() {
  if (config_state != NONE || !wifi_is_configured()) return false;
  start_connecting(saved_ssid, saved_password);
  return true;
}

bool wifi_manager_update() {
  bool connected = WiFi.isConnected();

  // Nobody could connect after power-up: offer the setup from a phone
  static bool auto_start_done = false;
  if (!auto_start_done && config_state == NONE && !ap_portal_data_is_active()) {
    if (connected) {
      auto_start_done = true;
    } else if (!wifi_is_configured() || millis() >= AP_AUTO_START_MS) {
      auto_start_done = true;
      ap_portal_start();
    }
  }

  if (config_state == TESTING) {
    if (trial_pending) {
      // Let the setup page reach the phone and the scan finish first
      if (millis() - trial_request_ms < 500 || ap_portal_is_scanning()) return false;
      trial_pending = false;
      start_connecting(new_ssid, new_password);
      return false;
    }
    if (connected) {
      save_credentials();
      config_state = NONE;
      trial_state = TRIAL_OK;
      ap_portal_finish();
      message("[WiFi] Connected. New settings saved.");
    } else if (millis() - attempt_start_ms >= WIFI_TEST_TIMEOUT_MS) {
      bool not_found = WiFi.status() == WL_NO_SSID_AVAIL;
      trial_state = not_found ? TRIAL_NOT_FOUND : TRIAL_FAILED;
      message(not_found
        ? "[WiFi] Network not found. Settings NOT changed, try again."
        : "[WiFi] Could not connect, check the password. Settings NOT changed, try again.");
      // go back to the old network while the user corrects the mistake
      if (wifi_is_configured()) start_connecting(saved_ssid, saved_password);
      else WiFi.disconnect();
      if (trial_from_portal) config_state = NONE;
      else if (not_found) ask_ssid();
      else ask_password();
      return false;
    }
  } else if (!connected && wifi_is_configured() &&
             !ap_portal_is_scanning() && !ap_portal_is_in_use() &&
             millis() - attempt_start_ms >= WIFI_RETRY_INTERVAL_MS) {
    message("[WiFi] Not connected, retrying.");
    start_connecting(saved_ssid, saved_password);
    return false;
  }

  bool just_connected = connected && !was_connected;
  if (was_connected && !connected) message("[WiFi] Connection lost.");
  was_connected = connected;
  if (just_connected) {
    n_connections += 1;
    message("[WiFi] Connected: " + WiFi.localIP().toString() + ", router " + WiFi.gatewayIP().toString());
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
      if (!wifi_password_is_valid(line)) {
        Serial.println("Password must have at least 8 and at most 64 characters.");
        ask_password();
        break;
      }
      // not trimmed: spaces can be a part of the password
      wifi_start_trial(String(new_ssid), line, false);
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
