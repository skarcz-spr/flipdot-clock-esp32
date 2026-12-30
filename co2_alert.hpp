#pragma once

// CO2 alert: when the air is bad, the clock shows CO2 and not only the time.

// Loads the saved threshold.
void co2_alert_init();

// Call with every pass of the main loop.
void co2_alert_update(bool reading_valid, float ppm);

bool co2_alert_is_active();
// Hides the alert until the air gets better and then bad again.
void co2_alert_dismiss();

// Thresholds to choose from in ppm, 0 = off
const int N_CO2_THRESHOLDS = 5;
extern const int co2_thresholds[N_CO2_THRESHOLDS];
int co2_alert_threshold();
// Saves it. Returns false if it is not one of co2_thresholds.
bool co2_alert_set_threshold(int ppm);

// Last CO2 value, or -1 if there is no sensor
int co2_alert_reading();

// Draws the warning triangle and "CO2" on screen_cursor
void co2_alert_draw(bool triangle_visible);
