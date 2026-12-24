#pragma once

struct Telemetry;

void displayBegin();
void displayRide(const Telemetry& t, int page, bool connected, int battery, bool workout, const char* status);
