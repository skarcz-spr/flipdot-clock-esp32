#pragma once

// Restarts the clock when the main loop has been stuck for WATCHDOG_MS.
// Everything that can keep the loop busy for longer has to call watchdog_feed().

// Call first in setup(), from the task of the main loop.
void watchdog_init();
// "The clock still works". Cheap, can be called very often.
void watchdog_feed();

bool watchdog_is_running();
// The longest time between two calls of watchdog_feed() since the start
unsigned long watchdog_longest_pause_ms();
// Why the clock has started, in a few words
const char *watchdog_start_reason();
