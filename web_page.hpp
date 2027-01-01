#pragma once

#include <WebServer.h>

// The common look of the two pages opened on a phone: styles, text made of dots
// and the Disconnect button.
//
// name: the title in dots, only letters from "DATA", "SETUP", "UPDATE" and "TEST"
// styles: more styles, "</style>" and <title>
// body: <main id=m> ... </main>
// script: has to define
//   AGAIN       text telling how to open the page again
//   stop()      called after disconnecting
// can_disconnect: false removes the button (then Q.isConnected is false in the script)
//   noAnswer()  called when the clock did not answer
void web_send_page(WebServer &server, const char *name, const char *styles, const char *body, const char *script,
                   bool can_disconnect = true, bool with_password = false);
// with_password: <main id=m> begins with a form asking for the password of the WiFi, and
// the body goes on after it. The script has to define
//   UNLOCK       where to send the answer, and the beginning of the text it is made from
//   NOPASS       text for a WiFi without a password
//   unlocked(r)  called with the answer of the clock when the password is right

// Adds a text in quotation marks. Network names come from strangers and can have any characters.
void web_add_json_text(String &out, const String &text);

// The icon of all pages, /icon.png
void web_send_icon(WebServer &server);
