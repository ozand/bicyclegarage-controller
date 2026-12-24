#include "voice.h"
#include "voice_match.h"
#include <M5Unified.h>

namespace {
enum class Phase { WaitRelease, Ready, Side, Face, Warmup, Recording };
Phase phase = Phase::WaitRelease;
uint32_t started;
voice::Templates words;
const char* status = nullptr;
int16_t block[voice::frameSize * 4];
voice::Frame frames[80];
int count;

void stopMic() {
    if (phase == Phase::Warmup || phase == Phase::Recording) M5.Mic.end();
    // Also wipe any partial block on cancellation or disconnection.
    for (volatile int16_t& sample : block) sample = 0;
    phase = Phase::WaitRelease;
}

uint8_t finish(const char*& hint) {
    stopMic();
    voice::Word word;
    if (!voice::summarize(frames, count, word)) {
        hint = "Try again";
        return 0;
    }
    return words.accept(word, hint);
}
} // namespace

uint8_t voiceUpdate(bool active, bool face, bool side, const char*& hint) {
    if (!active) {
        if (phase != Phase::WaitRelease) stopMic();
        status = nullptr;
        return 0;
    }
    const uint32_t now = millis();
    if (!status) status = !words.enrolled ? "Train CAMERA" : words.enrolled == 1 ? "Train LAP" : "Hold to talk";
    hint = status;
    if (phase == Phase::WaitRelease) {
        if (!face && !side) phase = Phase::Ready;
        return 0;
    }
    if (face && side) {
        stopMic();
        hint = status = "Cancelled";
        return 0;
    }
    if (phase == Phase::Ready) {
        if (face || side) {
            started = now;
            phase = face ? Phase::Face : Phase::Side;
        }
        return 0;
    }
    if (phase == Phase::Side) {
        if (now - started >= 650) {
            phase = Phase::WaitRelease;
            return 0xe0;
        }
        if (!side) {
            words = {};
            hint = status = "Train CAMERA";
            phase = Phase::WaitRelease;
        }
        return 0;
    }
    if (!face) {
        if (phase == Phase::Recording) {
            const uint8_t action = finish(status);
            hint = status;
            return action;
        }
        stopMic();
        return 0;
    }
    if (phase == Phase::Face) {
        if (now - started < 180) return 0;
        if (!M5.Mic.isEnabled() || !M5.Mic.begin()) {
            hint = status = "Mic unavailable";
            phase = Phase::WaitRelease;
            return 0;
        }
        count = 0;
        phase = Phase::Warmup;
        started = millis();
        hint = status = "Wait...";
        return 0;
    }
    // Allow the StickS3 ES8311 to settle after each power-up.
    if (phase == Phase::Warmup && now - started < 1100) return 0;
    if (now - started > 3500) {
        stopMic();
        hint = status = "Timed out";
        return 0;
    }
    if (M5.Mic.isRecording()) return 0;
    if (phase == Phase::Recording) {
        for (int i = 0; i < 4; ++i) frames[count++] = voice::analyze(block + i * voice::frameSize);
        if (count == 80) {
            stopMic();
            hint = status = "Too long";
            return 0;
        }
    }
    if (!M5.Mic.record(block, voice::frameSize * 4, 16000, false)) {
        stopMic();
        hint = status = "Mic error";
        return 0;
    }
    phase = Phase::Recording;
    hint = status = "Speak now";
    return 0;
}
