#pragma once

#include <Arduino.h>

// Loads saved credentials and starts connecting in the background.
void wifi_manager_init();

// Call often. Never blocks for the duration of a connection attempt.
// Returns true once for every newly established connection.
bool wifi_manager_update();

// Drops the connection and asks the saved network for an address again.
// Returns false if new settings are just being entered or tried out.
bool wifi_manager_reconnect();

// Reads the `config` dialog from the serial port. Never waits for input.
void wifi_manager_poll_serial();

bool wifi_is_configured();
// The network used now, empty if none is saved
const String &wifi_saved_ssid();
bool wifi_has_password();
// How many times the clock has connected since the start
int wifi_connections();
// Checks an HMAC-SHA256 of the message made with the password as the key, in lowercase hex
bool wifi_password_proves(const String &message, const String &code);

// Trying out new settings. They are saved only if the connection succeeds.
enum WifiTrialState : unsigned char {
  TRIAL_NONE,
  TRIAL_RUNNING,
  TRIAL_OK,
  TRIAL_FAILED,
  TRIAL_NOT_FOUND,
};
void wifi_start_trial(const String &ssid, const String &password, bool from_portal);
WifiTrialState wifi_trial_state();
const String &wifi_trial_ssid();
void wifi_trial_reset();
bool wifi_password_is_valid(const String &password);
