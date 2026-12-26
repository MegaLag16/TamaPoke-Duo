#pragma once
#include "link.h"

// The radio half of the peer-to-peer link, kept apart from link.cpp on purpose:
// link.cpp is pure protocol and compiles anywhere, including the desktop
// emulator, so it can be tested. Everything that touches ESP-NOW lives here and
// is stubbed out for the emulator, which has no radio at all.
//
// It has paired two real boards once and started a fight, which then dropped.
// Everything since is unproven on hardware: judge it by the numbers below.

bool linkNowBegin(Link *l);   // brings up WiFi + ESP-NOW; false if either fails
void linkNowEnd();            // frees the radio again -- it costs real current
bool linkNowUp();

// Hands received packets to the Link, on the MAIN loop. The ESP-NOW callback
// runs on the WiFi task and must not touch protocol state directly, so it only
// parks bytes in a ring that this drains. Call once a frame, alongside tick().
void linkNowPoll();

// Diagnostics, shown on the LAN screen and printed when the radio goes down:
// how many packets arrived, how many were sent, how many the radio reported
// as undelivered, and how many were dropped for coming from another device.
struct LinkNowStats {
  uint32_t rx, tx, txFail, foreign, overflow;
};
const LinkNowStats &linkNowStats();
int8_t linkNowRssi();         // dBm of the last frame heard, 0 = none yet
