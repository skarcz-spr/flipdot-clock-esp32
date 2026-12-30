#pragma once

// CO2 alert: when the air is bad, the clock shows CO2 and not only the time.

// Loads the saved threshold.
void co2_alert_init();

// Call with every pass of the main loop.
void co2_alert_update(bool reading_valid, float ppm);

bool co2_alert_is_active();
// Hides the alert until the air gets better and then bad again.
void co2_alert_dismiss();

// In ppm, or 0 if the alert is off
int co2_alert_threshold();
// The alert can be turned off without forgetting the threshold.
bool co2_alert_is_enabled();
void co2_alert_set_enabled(bool on);
int co2_alert_saved_threshold();
// Saves it. Returns false if it is not from CO2_ALERT_MIN to CO2_ALERT_MAX.
bool co2_alert_set_threshold(int ppm);

// Last CO2 value, or -1 if there is no sensor
int co2_alert_reading();

// Draws the warning triangle and "CO2" on screen_cursor
void co2_alert_draw(bool triangle_visible);
