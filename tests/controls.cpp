#include "controls.h"
#include <assert.h>
#include <stdio.h>
#include <vector>

struct Fixture {
    Controls controls;
    uint32_t t = 0;
    bool workout = false, paused = false;
    std::vector<uint8_t> got;

    // Bit mask: face 1, side 2, external up 4, external down 8.
    void poll(int mask, int ms) {
        for (int i = 0; i < ms; ++i) {
            uint8_t action = controls.update(t++, mask & 1, mask & 2, workout, paused,
                                             mask & 4, mask & 8);
            if (action) got.push_back(action);
        }
    }

    void tap(int key) {
        poll(key, 60);
        poll(0, 60);
    }

    void expect(std::initializer_list<uint8_t> actions) {
        assert(got == std::vector<uint8_t>(actions));
        got.clear();
    }
};

int main() {
    Fixture startup;
    startup.controls.shortcuts = false;
    startup.poll(4, 1000);
    startup.poll(5, 80);
    startup.poll(4, 350);
    startup.expect({1}); // Built-in shift only, no shift from the held input.
    assert(startup.controls.externalSeen == 0);
    startup.poll(0, 60);
    startup.poll(8, 10); // bounce
    startup.poll(0, 50);
    assert(startup.controls.externalSeen == 0);
    startup.tap(8);
    assert(startup.controls.externalSeen == 2);
    startup.tap(4);
    assert(startup.controls.externalSeen == 3);
    startup.expect({2, 1});
    Fixture f;
    f.controls.shortcuts = false;
    for (int i = 0; i < 10; ++i) {
        f.poll(1, 10);
        f.poll(0, 10);
    }
    f.poll(0, 300);
    f.expect({});
    f.tap(1);
    f.poll(0, 220);
    f.expect({});
    f.poll(0, 1);
    f.expect({1});
    f.tap(1);
    f.tap(1);
    f.poll(0, 400);
    f.expect({2});
    f.tap(2);
    f.poll(0, 300);
    f.tap(2);
    f.tap(2);
    f.expect({0x11, 0x12});
    f.tap(1);
    f.tap(2);
    f.poll(0, 300);
    f.expect({1, 0x11});
    f.poll(1, 2000);
    f.poll(0, 500);
    f.poll(2, 900);
    f.poll(0, 500);
    f.expect({0xe0, 0xe1});
    f.poll(1, 90);
    f.poll(3, 100);
    f.poll(2, 1000);
    f.poll(0, 300);
    f.expect({0xe2});
    f.poll(3, 1000);
    f.poll(0, 500);
    f.expect({0xe3});
    f.tap(1);
    f.workout = true;
    f.poll(0, 500);
    f.expect({});
    f.tap(1);
    f.poll(0, 300);
    f.tap(1);
    f.tap(1);
    f.tap(2);
    f.poll(0, 300);
    f.paused = true;
    f.tap(2);
    f.poll(0, 300);
    f.tap(2);
    f.tap(2);
    f.expect({0x30, 0x31, 0x33, 0x34, 0x32});
    f.tap(4);
    f.tap(8);
    f.expect({0x30, 0x31});
    f.workout = false;
    f.poll(0, 60);
    f.poll(4, 1500);
    f.poll(0, 50);
    f.tap(8);
    f.tap(12);
    f.expect({1, 1, 1, 1, 1, 2, Controls::ToggleFront});
    f.t = UINT32_MAX - 100;
    f.controls.doubleMs = 400;
    f.tap(2);
    f.poll(0, 250);
    f.tap(2);
    f.expect({0x12});
    f.controls.doubleMs = 130;
    f.tap(1);
    f.poll(0, 130);
    f.tap(1);
    f.poll(0, 130);
    f.expect({1, 1});
    for (bool shortcuts : {false, true}) {
        Fixture e;
        e.controls.shortcuts = shortcuts;
        e.poll(0, 50);
        e.poll(4, 45);
        e.poll(12, 300);
        e.poll(8, 1100);
        e.poll(0, 500);
        e.expect({Controls::ToggleFront});
        e.tap(4);
        e.tap(12);
        e.poll(0, 300);
        e.expect({1, Controls::ToggleFront});
        e.tap(8);
        e.poll(8, 40);
        e.poll(12, 70);
        e.poll(0, 300);
        e.expect({2, Controls::ToggleFront});
        e.t = UINT32_MAX - 100;
        e.poll(8, 2000);
        e.poll(0, 300);
        e.expect({2, 2, 2, 2, 2});
        e.poll(4, 550);
        e.poll(12, 300);
        e.poll(0, 400);
        if (shortcuts) e.expect({1});
        else e.expect({1, 1});
        e.workout = true;
        e.poll(0, 60);
        e.poll(4, 2000);
        e.poll(0, 60);
        e.tap(12);
        e.tap(8);
        e.expect({0x30, 0x31});
        e.poll(4, 200);
        e.workout = false;
        e.poll(4, 1000);
        e.poll(0, 500);
        e.expect({0x30}); // A held workout key cannot become a rear shift.
        e.poll(8, 30);
        e.controls = Controls{}; // reconnect while a switch is closed
        e.poll(8, 1200);
        assert(e.controls.externalSeen == 0);
        e.poll(0, 500);
        e.expect({});
    }
    Fixture d;
    d.controls.shortcuts = true;
    d.poll(0, 50);
    d.tap(4);
    d.tap(4);
    d.tap(8);
    d.tap(8);
    d.poll(0, 400);
    d.expect({0xe2, 0x40});
    d.tap(4);
    d.poll(0, 190);
    d.poll(4, 150); // second press spans the end of the double-click window
    d.poll(0, 500);
    d.expect({0xe2});
    d.tap(8);
    d.poll(0, 300);
    d.expect({2});
    d.tap(4);
    d.workout = true;
    d.poll(0, 400);
    d.expect({});
    Fixture mode;
    mode.poll(0, 60);
    mode.poll(3, 670); // 20 ms debounce + 650 ms, final tick still pending
    mode.expect({});
    mode.poll(3, 1);
    mode.expect({0xe3});
    mode.workout = true; // host acknowledgment while both keys are still down
    mode.poll(3, 1300);
    mode.poll(0, 100);
    mode.tap(4);
    mode.tap(8);
    mode.poll(3, 900);
    mode.poll(0, 300);
    mode.expect({0x30, 0x31, 0xe3});
    for (int first : {1, 2}) {
        Fixture stagger;
        stagger.poll(0, 100);
        stagger.poll(first, 180);
        stagger.poll(3, 780);
        stagger.poll(first, 180);
        stagger.poll(0, 300);
        stagger.expect({0xe3}); // no pass, page change, calibration or shift
    }
    Fixture rapid;
    rapid.poll(0, 100);
    rapid.tap(4);
    rapid.tap(4);
    rapid.tap(8);
    rapid.tap(8);
    rapid.poll(0, 300);
    if (rapid.controls.shortcuts) rapid.expect({0xe2, 0x40});
    else rapid.expect({1, 1, 2, 2});
    puts("Controls tests passed");
}
