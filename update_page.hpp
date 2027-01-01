#pragma once

#include <WebServer.h>

// Page for uploading a new program without the USB cable, only in the home
// network. The password is the one of the WiFi.
//
// The password never leaves the browser: the page answers a random question from
// the clock with an HMAC of it. The answer sent with a program also covers the
// checksum of the file, so nobody can swap it on the way.
//
// The program goes to the free one of two places in flash. The previous one stays
// and starts again if the new one does not get as far as update_page_confirm().

void update_page_send(WebServer &server);
// The question, the version of the program, and how long to wait after wrong passwords
void update_page_send_info(WebServer &server);
// Checks the password alone
void update_page_unlock(WebServer &server);

// For the test page. Checks the answer to the question, made from a text that begins
// with "start": "ok", "wrong", "old" (ask for a new question) or "wait" (too many wrong ones).
const char *update_page_check(WebServer &server, const char *start);
// Sends the result together with a new question
void update_page_answer(WebServer &server, const char *result, const char *session = "");

// The server has to collect this header
#define UPDATE_HEADER "X-Update"
// Receives the file, called for every part of it. The function gets the progress in percent.
void update_page_receive(WebServer &server, bool allowed, void (*on_progress)(int percent));
// Called once at the end, tells the page how it went
void update_page_finish(WebServer &server);

// A new program is ready and the page has got the answer: time to restart
bool update_page_wants_restart();
// This program works, stay with it
void update_page_confirm();
