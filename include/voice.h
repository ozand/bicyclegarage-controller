#pragma once

#include <stdint.h>

// Call every loop, including while inactive, to stop capture on page changes.
uint8_t voiceUpdate(bool active, bool face, bool side, const char*& hint);
