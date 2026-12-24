#pragma once

#include <math.h>
#include <stdint.h>

// Accept a signed rate about gravity in degrees per second, positive to the right.
// All intervals use unsigned millis() differences, including across rollover.
struct Steering {
    enum { Pass = 101, None = 102 };
    bool ready = false;
    float thresholdDeg = 9.0f;
    float deadbandDeg = 3.0f;

    void reset() {
        ready = false;
        started = false;
        active = false;
        latched = false;
        settling = false;
        samples = 0;
        bias = filtered = angle = 0.0f;
    }

    int update(uint32_t now, float gyroDps, bool manual) {
        const bool release = active;
        if (!isfinite(gyroDps) || fabsf(gyroDps) > 2000.0f) {
            reset();
            return release ? 0 : None;
        }
        const uint32_t elapsed = now - last;
        if (!started || elapsed > 200 || manual != mode) {
            reset();
            mode = manual;
            started = true;
            last = now;
            return release ? 0 : None;
        }
        if (!elapsed) return None;
        last = now;
        if (!ready) {
            // Moving during the stationary window invalidates the entire average.
            if (fabsf(gyroDps) > 3.0f || (samples && fabsf(gyroDps - bias) > 1.5f)) {
                samples = 0;
                return None;
            }
            if (!samples) since = now;
            bias += (gyroDps - bias) / ++samples;
            ready = samples >= 25 && now - since >= 1000;
            return None;
        }

        const float dt = elapsed * 0.001f;
        const float threshold = fminf(30.0f, fmaxf(5.0f, thresholdDeg));
        const float dead = fminf(threshold - 1.0f, fmaxf(1.0f, deadbandDeg));
        const float rate = gyroDps - bias;
        // Adapt only near rest. Never learn a deliberate turn as a new bias.
        if (fabsf(rate) < 1.2f) bias += rate * dt / 4.0f;
        filtered += (rate - filtered) * dt / (0.04f + dt);
        if (fabsf(filtered) > 1.5f) angle += filtered * dt;
        angle = fminf(90.0f, fmaxf(-90.0f, angle));

        const float magnitude = fabsf(angle);
        if (magnitude < dead && fabsf(filtered) < 3.0f) {
            if (!settling) since = now;
            settling = true;
            if (now - since >= 180) {
                angle = 0.0f;
                latched = false;
            }
        } else {
            settling = false;
        }

        if (!manual) {
            // Use the host's traffic side. A held turn and its return are one gesture.
            if (!latched && magnitude >= threshold) {
                latched = true;
                if (angle * filtered > 0.0f && fabsf(filtered) >= 15.0f) return Pass;
            }
            return None;
        }

        if (magnitude <= dead) {
            active = false;
            return release ? 0 : None;
        }
        if (active && now - sent < 100) return None;
        active = true;
        sent = now;
        const float strength = (magnitude - dead) * 100.0f / (threshold - dead);
        const int percent = static_cast<int>(fminf(100.0f, strength) + 0.5f);
        return angle < 0.0f ? -percent : percent;
    }

private:
    bool started = false, mode = false, active = false, latched = false, settling = false;
    uint32_t last = 0, since = 0, sent = 0, samples = 0;
    float bias = 0.0f, filtered = 0.0f, angle = 0.0f;
};
