#pragma once

#include <stdint.h>

// Built-in gestures are one-shot. Only external rear shifts can repeat.
struct Controls {
    enum : uint8_t { ToggleFront = 0xe4 };
    uint16_t doubleMs = 260;
#if defined(BG_EXTERNAL_SHORTCUTS) && BG_EXTERNAL_SHORTCUTS
    bool shortcuts = true;
#else
    bool shortcuts = false;
#endif

    // A held shifter must not fire on connection or block the built-in keys.
    bool externalReady = false;
    uint8_t externalSeen = 0; // Debounced G5/G6 input mask since the last reset.

    uint8_t update(uint32_t now, bool face, bool side, bool workout, bool paused,
                   bool extUp = false, bool extDown = false) {
        const uint8_t keys = builtIn.read(now, face, side);
        if (!extUp && !extDown) externalReady = true;
        const uint8_t extra = externalReady ? external.read(now, extUp, extDown) : 0;
        externalSeen |= extra;
        // Built-in gestures and mode changes cancel a held or pending shifter.
        const bool blocked = keys || held || pending || workout != lastWorkout;
        if (blocked) {
            shifter = Shifter{};
            external = Pair{};
            externalReady = !extUp && !extDown;
        }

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
        if (blocked || !externalReady) return action;
        return shifter.read(now, extra, workout, shortcuts && !workout, doubleMs);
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

    struct Shifter {
        enum : uint8_t { MaxShifts = 5 };
        uint8_t key = 0, count = 0, waiting = 0;
        uint32_t start = 0, last = 0, released = 0;

        uint8_t read(uint32_t now, uint8_t input, bool workout, bool shortcuts, uint16_t window) {
            if (waiting && ((!key && now - released >= window) || (input && input != waiting))) {
                const uint8_t single = waiting;
                waiting = 0;
                return single;
            }
            if (!key && input) {
                key = input;
                start = now;
            }
            if (!key) return 0;
            if (input == 3 && !count) {
                // Consume both releases even if one finger comes off first.
                waiting = 0;
                count = MaxShifts;
                key = 3;
                return workout ? 0 : ToggleFront;
            }
            if (!input) {
                const uint8_t single = key;
                key = 0;
                if (count) {
                    count = 0;
                    return 0;
                }
                if (!shortcuts) return click(1, single == 2, workout, false);
                if (waiting) {
                    waiting = 0;
                    return single == 1 ? 0xe2 : 0x40;
                }
                waiting = single;
                released = now;
                return 0;
            }
            if (input != key) {
                count = MaxShifts; // No more actions until both contacts open.
                return 0;
            }
            if (!count) {
                if (now - start < (shortcuts ? 500u : 80u)) return 0;
                waiting = 0;
            } else if (workout || count >= MaxShifts || now - start < 500 || now - last < 220) {
                return 0;
            }
            last = now;
            ++count;
            return click(1, key == 2, workout, false);
        }
    } shifter;

    uint8_t held = 0, pending = 0;
    uint32_t started = 0, ended = 0;
    bool second = false, consumed = false, lastWorkout = false;

    static uint8_t click(uint8_t key, bool twice, bool workout, bool paused) {
        if (key == 1) return workout ? (twice ? 0x31 : 0x30) : (twice ? 2 : 1);
        if (!workout) return twice ? 0x12 : 0x11;
        return twice ? 0x32 : paused ? 0x34 : 0x33;
    }
};
