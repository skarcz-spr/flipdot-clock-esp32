#pragma once

// Restarts the clock when the main loop has been stuck for WATCHDOG_MS.
// Everything that can keep the loop busy for longer has to call watchdog_feed().

// Call first in setup(), from the task of the main loop.
void watchdog_init();
// "The clock still works". Cheap, can be called very often.
void watchdog_feed();
