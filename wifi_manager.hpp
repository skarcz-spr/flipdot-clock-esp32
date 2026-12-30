#pragma once

// Loads saved credentials and starts connecting in the background.
void wifi_manager_init();

// Call often. Never blocks for the duration of a connection attempt.
// Returns true once for every newly established connection.
bool wifi_manager_update();

// Reads the `config` dialog from the serial port. Never waits for input.
void wifi_manager_poll_serial();

bool wifi_is_configured();
