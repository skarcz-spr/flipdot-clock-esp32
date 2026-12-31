#pragma once

#include <Arduino.h>

// Two routers can give out addresses in one network. The clock takes the first
// answer, so without this it could never get an address from the slower one.
// Answers from one refused router are dropped before the network code sees them.

// Loads the refused router from flash. Call before connecting.
void dhcp_filter_init();

// The router that gave the last address, 0 if unknown
uint32_t dhcp_filter_last_server();

uint32_t dhcp_filter_refused();
void dhcp_filter_refuse(uint32_t server); // 0 = accept all
// Keeps the current choice after power-off
void dhcp_filter_save();

// The server that sent this Ethernet frame if it is a DHCP answer, otherwise 0
uint32_t dhcp_server_of_frame(const uint8_t *frame, size_t length);
