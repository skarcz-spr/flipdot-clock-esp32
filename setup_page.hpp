#pragma once

#include <WebServer.h>

// Page for setting the WiFi, the CO2 alert and the time. It gets its data from
// /settings and sends changes to /connect, /scan, /co2 and /time (ap_portal.cpp).
void setup_page_send(WebServer &server);
