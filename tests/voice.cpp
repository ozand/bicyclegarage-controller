#include "voice_match.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Numeric feature fixtures only. No microphone or recorded speech required.
static voice::Word fixture(int band, float gain, int duration) {
    voice::Frame frames[64] = {};
    for (int i = 0; i < duration; ++i) {
        auto& frame = frames[i + 6];
        frame.energy = (i < duration / 2 ? 300.0f : 600.0f) * gain;
        frame.bins[band] = 0.8f;
        frame.bins[band + 1] = 0.2f;
    }
    voice::Word out;
    assert(voice::summarize(frames, duration + 12, out));
    return out;
}

int main() {
    int16_t silent[voice::frameSize] = {};
    auto ns = voice::analyze(silent);
    assert(ns.energy == 0 && ns.bins[0] == 0);
    voice::Frame frames[64] = {};
    voice::Word ignored;
    assert(!voice::summarize(frames, 0, ignored));
    assert(!voice::summarize(frames, 40, ignored));
    for (auto& f : frames) f.energy = 500;
    assert(!voice::summarize(frames, 64, ignored));
    for (auto& f : frames) f.energy = 0;
    frames[8].energy = 8000;
    assert(!voice::summarize(frames, 64, ignored));

    voice::Templates trained;
    const char* hint = nullptr;
    auto camera = fixture(1, 1, 24);
    auto lap = fixture(5, 1, 24);
    assert(trained.accept(camera, hint) == 0);
    assert(trained.enrolled == 1);
    assert(trained.accept(camera, hint) == 0);
    assert(trained.enrolled == 1);
    assert(trained.accept(lap, hint) == 0);
    assert(trained.enrolled == 2);
    assert(trained.accept(fixture(1, 0.7f, 36), hint) == 0x40);
    assert(trained.accept(fixture(5, 1.5f, 12), hint) == 0x35);
    assert(trained.accept(fixture(3, 1, 24), hint) == 0);
    assert(strcmp(hint, "No match") == 0);

    auto ambiguous = camera;
    for (auto& x : ambiguous.shape) {
        x.bins[1] = 0.4f;
        x.bins[2] = 0.1f;
        x.bins[5] = 0.4f;
        x.bins[6] = 0.1f;
    }
    assert(trained.accept(ambiguous, hint) == 0);
    trained = {};
    assert(trained.enrolled == 0);
    puts("Voice feature tests passed");
}
