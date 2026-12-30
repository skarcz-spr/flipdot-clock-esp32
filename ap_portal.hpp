#pragma once

// WiFi setup from a phone: the clock opens its own network with a setup page.

// Opens the network, or extends the time if it is already open.
void ap_portal_start();
// Call often.
void ap_portal_update();
// New settings work: leave the page up for a moment, then close the network.
void ap_portal_finish();

// Returns true once after the user has set the time from the phone
bool ap_portal_take_time_set();

bool ap_portal_is_active();
bool ap_portal_is_scanning();
bool ap_portal_has_clients();
