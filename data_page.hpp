#pragma once

#include <WebServer.h>

// Page with charts of the saved readings and a CSV file to download

void data_page_send(WebServer &server);
// Readings for the charts from the last ?h= hours, averaged to at most 240 points,
// and statistics of CO2 calculated from all readings from that time
void data_page_send_json(WebServer &server);
// All readings. The function gets the progress in percent.
void data_page_send_csv(WebServer &server, void (*on_progress)(int percent));
