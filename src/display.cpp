#include "display.h"
#include "telemetry.h"
#include <M5Unified.h>
#include <cstdio>
#include <cstring>

namespace {
constexpr int missing = Telemetry::missing;
constexpr uint32_t ink = 0x071510, panel = 0x102B21, mint = 0x76FF93;
constexpr uint32_t paper = 0xF5FFF9, muted = 0xA8C9B8, amber = 0xFFBF65;
M5Canvas screen;
bool ready = false;

// Keep the highest legible weight, even for four-digit power or a long status.
void label(int x, int y, int width, const char* text, uint32_t color, int size = 0) {
    const lgfx::IFont* const fonts[] = {&lgfx::fonts::Font2, &lgfx::fonts::FreeSansBold9pt7b,
                                       &lgfx::fonts::FreeSansBold12pt7b, &lgfx::fonts::FreeSansBold18pt7b};
    screen.setFont(fonts[size]);
    while (size && screen.textWidth(text) > width) screen.setFont(fonts[--size]);
    char trimmed[36];
    if (screen.textWidth(text) > width) {
        snprintf(trimmed, sizeof(trimmed), "%s", text);
        size_t length = strlen(trimmed);
        while (length && screen.textWidth(trimmed) > width) trimmed[--length] = 0;
        text = trimmed;
    }
    screen.setTextColor(color);
    screen.drawString(text, x, y);
}

void metric(int x, int y, int width, int value, int size, bool tenths = false, const char* suffix = "") {
    char text[24];
    if (value == missing) {
        label(x, y, width, "--", muted, size);
        return;
    }
    if (tenths) {
        const int magnitude = abs(value);
        snprintf(text, sizeof(text), "%s%d.%d%s", value < 0 ? "-" : "", magnitude / 10, magnitude % 10, suffix);
    } else {
        snprintf(text, sizeof(text), "%d%s", value, suffix);
    }
    label(x, y, width, text, size == 3 ? mint : paper, size);
}

void fraction(int x, int width, int value, int total, int size) {
    if (value == missing || total == missing) {
        metric(x, 66, width, value, size);
        return;
    }
    char text[24];
    snprintf(text, sizeof(text), "%d/%d", value, total);
    label(x, 66, width, text, size == 3 ? mint : paper, size);
}

void captions(const char* primary, const char* left, const char* right) {
    label(60, 34, 106, primary, muted);
    label(148, 34, 56, left, muted);
    label(207, 34, 56, right, muted);
}
} // namespace

void displayBegin() {
    M5.Display.setRotation(1);
    screen.setColorDepth(16);
    if (!screen.createSprite(240, 135)) {
        // Keep the controller usable if a 16-bit buffer cannot be allocated.
        screen.setColorDepth(8);
        if (!screen.createSprite(240, 135)) {
            M5.Display.fillScreen(ink);
            M5.Display.drawString("Display memory low", 6, 8);
            return;
        }
    }
    screen.setTextDatum(lgfx::textdatum_t::middle_center);
    ready = true;
}

void displayRide(const Telemetry& t, int page, bool connected, int battery, bool workout, const char* status) {
    if (!ready) return;
    screen.fillScreen(ink);
    screen.fillCircle(8, 10, 4, connected ? mint : amber);
    label(42, 10, 56, page == 3 ? "VOICE" : page == 1 ? "CLIMB" : page == 2 ? "GROUP" : t.erg ? "ERG" : workout ? "KEYS" : t.active ? "SIM" : "RIDE", paper);
    const bool message = status && status[0];
    char mode[24];
    const char* link=connected ? "BLE linked" : "Pair via BLE";
    if ((page==1 || page==2) && t.active) {
        if (t.targetWatts()!=missing) {
            snprintf(mode,sizeof(mode),"ERG %d W",t.targetWatts());
            link=mode;
        } else link=t.erg ? "ERG" : "SIM";
    }
    label(130, 10, 118, message && page != 3 ? status : link, connected ? mint : amber);
    metric(215, 10, 46, battery >= 0 && battery <= 100 ? battery : missing, 0, false, "%");

    if (page == 3) {
        screen.fillRoundRect(3, 22, 234, 46, 8, panel);
        label(120, 45, 222, message ? status : connected ? "Ready" : "Disconnected", connected ? mint : amber, 2);
        label(120, 82, 226, "Hold face to talk", paper, 1);
        label(120, 104, 226, "Tap side to clear", muted);
        label(120, 123, 226, "Hold side to exit", muted);
    } else if (!connected) {
        label(120, 57, 224, "BicycleGarage", mint, 2);
        label(120, 93, 226, "OpenBikeControl", paper, 1);
        label(120, 118, 226, "Waiting for a connection", muted);
    } else {
        screen.fillRoundRect(3, 22, 234, 66, 8, panel);
        if (page == 1) {
            captions("TO TOP", "UP m", "NEXT");
            metric(60, 67, 104, t.climbM, 3, false, " m");
            metric(148, 66, 56, t.ascentM, 2);
            metric(207, 66, 56, t.nextGrade10, 2, true, "%");
        } else if (page == 2) {
            captions("DRAFT", "POS", "GAP m");
            metric(60, 67, 104, t.draft, 3, false, "%");
            fraction(148, 56, t.position, t.groupSize, 2);
            metric(207, 66, 56, t.gap10, 2, true);
        } else if (t.erg && t.managed) {
            label(120, 34, 222, t.structured() ? "WORKOUT TARGET" : "TARGET POWER", muted);
            metric(120, 66, 222, t.targetWatts(), 3, false, " W");
        } else {
            captions("GEAR", "FRONT", "REAR");
            fraction(60, 102, t.gear, t.gears, 3);
            metric(148, 66, 56, t.front, 2);
            metric(207, 66, 56, t.rear, 2);
        }

        const char* const units[] = {"WATTS", "RPM", "BPM", "GRADE"};
        for (int i = 0; i < 4; ++i) label(30 + 60 * i, 99, 58, units[i], muted);
        metric(30, 121, 58, t.power, 1);
        metric(90, 121, 58, t.cadence, 1);
        metric(150, 121, 58, t.hr, 1);
        metric(210, 121, 58, t.grade10, 1, true, "%");
    }
    screen.pushSprite(&M5.Display, 0, 0);
}
