#pragma once

#include <Arduino.h>

// WiFi setup from a phone: the clock opens its own network with a setup page.

// Loads the settings from flash.
void ap_portal_init();

// Opens the network, or extends the time if it is already open.
void ap_portal_start();
// Opens another network with a page with the saved readings, for DATA_AP_MAX_CLIENTS devices.
// Nothing can be changed there, the page can only close the network. Only one of the two networks can be open.
void ap_portal_start_data();
bool ap_portal_data_is_active();
// The function is called while the CSV file is being sent, with the progress in percent
void ap_portal_on_download(void (*callback)(int percent));
// The same while a new program is being received, before the clock restarts with it
void ap_portal_on_update(void (*callback)(int percent));

// Call often.
void ap_portal_update();
// New settings work: leave the page up for a moment, then close the network.
void ap_portal_finish();

// Returns true once after the user has set the time or the CO2 alert from the phone,
// or has disconnected from the setup network
bool ap_portal_take_back_to_time();

// The page with the readings can also be opened from the home network, by many
// devices. From there only the buttons of the clock can be pressed, and with the
// password of the WiFi the program can be changed.
bool ap_portal_home_page_is_enabled();

struct ClockButtons {
  int selected;  // TIME, TEMP, RH%, CO2
  int animation; // that is being played, 0 = none
  bool dark;     // the clock shows the moon
  bool busy;     // the clock shows something about its networks
  bool gps;      // GPS has a signal and gives the time
};
// The functions work like a short press of a button, or start an animation
void ap_portal_on_buttons(void (*press)(int button), void (*play)(int animation), ClockButtons (*state)());

// These are only about the setup network
bool ap_portal_is_active();
bool ap_portal_is_scanning();
// Name of the network that is open
const String &ap_portal_network_name();
bool ap_portal_has_clients();
// Somebody is connected to any of the two networks
bool ap_portal_is_in_use();
// The page with the readings was used in the home network in the last minute
bool ap_portal_home_in_use();
