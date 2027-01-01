#pragma once

#include <Arduino.h>

// What the clock has been doing: short messages for the serial port, the last
// MESSAGES_KEPT of them also for the test page. They stay in RAM when the clock
// restarts, so after a fault they show what happened before it. Without power they are lost.
// Do not put passwords or the name of the WiFi here: the page has a button for copying them.

// Call before the first message.
void messages_init();

// Can be called from any task. The same text again and again takes one place.
void message(const String &text);

// Adds [[number, seconds since the start, how many times, "text"], ...] to the JSON,
// beginning with that number, from the oldest one
void messages_add_json(String &out, uint32_t first);
// Number of the newest one, 0 = none
uint32_t messages_last();
