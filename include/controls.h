#pragma once

#include <stdint.h>

// Poll logical pressed states. Events are one-shot, never repeated while held.
struct Controls {
    uint16_t doubleMs = 260;

    // A held shifter must not fire on connection or block the built-in keys.
    bool externalReady = false;

    uint8_t update(uint32_t now, bool face, bool side, bool workout, bool paused,
                   bool extUp = false, bool extDown = false) {
        const uint8_t keys = builtIn.read(now, face, side);
        if (!extUp && !extDown) externalReady = true;
        const uint8_t extra = externalReady ? external.read(now, extUp, extDown) : 0;
        const bool extraPress = extra && !lastExtra;
        lastExtra = extra;

        if (workout != lastWorkout) {
            lastWorkout = workout;
            pending = 0;
            second = false;
            if (held) consumed = true;
        }

        if (held) {
            if (consumed) {
                if (!keys) held = 0;
                return 0;
            }
            if (keys == 3 && held != 3) {
                held = 3;
                started = now;
                second = false;
            }
            if (keys == held) {
                if (now - started < 650) return 0;
                consumed = true;
                return held == 3 ? 0xe3 : held == 1 ? 0xe0 : 0xe1;
            }
            // On a chord, releasing either button completes the gesture.
            // Ignore the other button until it too has been released.
            if (held == 3) {
                consumed = true;
                if (!keys) held = 0;
                return 0xe2;
            }
            const uint8_t released = held;
            held = 0;
            if (second) {
                second = false;
                return click(released, true, workout, paused);
            }
            pending = released;
            ended = now;
        }

        const bool expired = pending && now - ended >= doubleMs;
        uint8_t action = 0;
        if (keys) {
            held = keys;
            consumed = false;
            started = now;
            second = !expired && pending == keys;
            if (pending && !second) action = click(pending, false, workout, paused);
            pending = 0;
        } else if (expired) {
            action = click(pending, false, workout, paused);
            pending = 0;
        }
        if (!action && !held && !pending && extraPress && extra != 3)
            action = click(1, extra == 2, workout, paused);
        return action;
    }

private:
    struct Pair {
        uint8_t sample = 0, stable = 0;
        uint32_t changed = 0;
        uint8_t read(uint32_t now, bool first, bool other) {
            const uint8_t value = uint8_t(first) | (uint8_t(other) << 1);
            if (sample != value) {
                sample = value;
                changed = now;
            } else if (now - changed >= 20) {
                stable = value;
            }
            return stable;
        }
    } builtIn, external;

    uint8_t held = 0, pending = 0, lastExtra = 0;
    uint32_t started = 0, ended = 0;
    bool second = false, consumed = false, lastWorkout = false;

    static uint8_t click(uint8_t key, bool twice, bool workout, bool paused) {
        if (key == 1) return workout ? (twice ? 0x31 : 0x30) : (twice ? 2 : 1);
        if (!workout) return twice ? 0x12 : 0x11;
        return twice ? 0x32 : paused ? 0x34 : 0x33;
    }
};
