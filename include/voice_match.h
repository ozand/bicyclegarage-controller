#pragma once

#include <math.h>
#include <stdint.h>

// Speaker-specific matching for two deliberately distinct short words.
// Raw PCM is consumed in 20 ms frames and never stored in the templates.
namespace voice {
constexpr int frameSize = 320;
constexpr int bands = 8;
constexpr int slices = 12;

struct Frame {
    float energy;
    float bins[bands];
};

inline Frame analyze(const int16_t* pcm) {
    // Two resonators per band, spanning the lower speech spectrum at 16 kHz.
    static const int frequencies[] = {160, 240, 340, 430, 520, 670, 780, 940,
                                      1120, 1300, 1510, 1720, 1970, 2300, 2750, 3400};
    Frame f = {};
    float mean = 0;
    for (int i = 0; i < frameSize; ++i) mean += pcm[i];
    mean /= frameSize;
    for (int i = 0; i < frameSize; ++i) {
        const float x = pcm[i] - mean;
        f.energy += x * x;
    }
    f.energy = sqrtf(f.energy / frameSize);
    float sum = 0;
    for (int j = 0; j < bands * 2; ++j) {
        const float coeff = 2 * cosf(6.2831853f * frequencies[j] / 16000);
        float a = 0, b = 0;
        for (int i = 0; i < frameSize; ++i) {
            const float v = pcm[i] - mean + coeff * a - b;
            b = a;
            a = v;
        }
        const float magnitude = sqrtf(fmaxf(0, a * a + b * b - coeff * a * b));
        f.bins[j / 2] += magnitude;
        sum += magnitude;
    }
    if (sum > 0) for (float& x : f.bins) x /= sum;
    return f;
}

struct Word {
    Frame shape[slices];
    float distance(const Word& other) const {
        float total = 0;
        for (int i = 0; i < slices; ++i) {
            const Frame& a = shape[i];
            const Frame& b = other.shape[i];
            total += 0.4f * fabsf(a.energy - b.energy);
            for (int j = 0; j < bands; ++j) total += 0.5f * fabsf(a.bins[j] - b.bins[j]);
        }
        return total / slices;
    }
};

inline bool summarize(const Frame* frames, int count, Word& word) {
    float peak = 0, average = 0;
    for (int i = 0; i < count; ++i) {
        peak = fmaxf(peak, frames[i].energy);
        average += frames[i].energy;
    }
    if (peak < 100 || average > 0.80f * peak * count) return false;
    const float gate = peak * 0.15f;
    int start = 0, end = count;
    while (start < end && frames[start].energy < gate) ++start;
    while (end > start && frames[end - 1].energy < gate) --end;
    if (end - start < slices) return false;
    int audible = 0;
    for (int i = 0; i < slices; ++i) {
        const int from = start + i * (end - start) / slices;
        const int to = start + (i + 1) * (end - start) / slices;
        Frame& slice = word.shape[i];
        slice = {};
        for (int j = from; j < to; ++j) {
            slice.energy += frames[j].energy / peak;
            if (frames[j].energy < gate) continue;
            ++audible;
            for (int k = 0; k < bands; ++k) slice.bins[k] += frames[j].bins[k];
        }
        slice.energy /= to - from;
        for (float& bin : slice.bins) bin /= to - from;
    }
    return audible >= 8;
}

struct Templates {
    Word camera = {}, lap = {};
    uint8_t enrolled = 0;

    uint8_t accept(const Word& word, const char*& hint) {
        if (!enrolled) {
            camera = word;
            enrolled = 1;
            hint = "Train LAP";
            return 0;
        }
        const float a = camera.distance(word);
        if (enrolled == 1) {
            if (a < 0.32f) {
                hint = "Repeat LAP";
                return 0;
            }
            lap = word;
            enrolled = 2;
            hint = "Hold to talk";
            return 0;
        }
        const float b = lap.distance(word);
        if (fminf(a, b) > 0.27f || fabsf(a - b) < 0.09f) {
            hint = "No match";
            return 0;
        }
        hint = a < b ? "Camera" : "Lap";
        return a < b ? 0x40 : 0x35;
    }
};
} // namespace voice
