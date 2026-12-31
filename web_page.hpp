#pragma once

#include <WebServer.h>

// The common look of the two pages opened on a phone: styles, text made of dots
// and the Disconnect button.
//
// name: the title in dots, only letters from "DATA", "SETUP" and "UPDATE"
// styles: more styles, "</style>" and <title>
// body: <main id=m> ... </main>
// script: has to define
//   AGAIN       text telling how to open the page again
//   stop()      called after disconnecting
// can_disconnect: false removes the button (then Q.isConnected is false in the script)
//   noAnswer()  called when the clock did not answer
void web_send_page(WebServer &server, const char *name, const char *styles, const char *body, const char *script,
                   bool can_disconnect = true);

// The icon of all pages, /icon.png
void web_send_icon(WebServer &server);
