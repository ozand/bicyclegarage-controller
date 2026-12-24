#pragma once

#include <stddef.h>
#include <stdint.h>

// Call these functions from the main loop, not from interrupts. Poll the
// connection once per iteration so a disconnect clears state before advertising.
void radioBegin();
void radioStatus(uint8_t flags, uint8_t page, int battery, int gear, int front, int rear);
bool radioConnected();
void radioButton(uint8_t code, bool down);
void radioValue(uint8_t code, uint8_t value);
bool radioSupports(uint8_t code);

// Independent extension. Each frame fits the minimum 23-byte ATT MTU.
// radioRead requires a 20-byte buffer. n is the received length, zero on failure.
bool radioEventsSubscribed();
bool radioEvent(const uint8_t* data, size_t n);
bool radioRead(uint8_t* buf, size_t& n);
