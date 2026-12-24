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
    startup.poll(4, 1000);
    startup.poll(5, 80);
    startup.poll(4, 350);
    startup.expect({1}); // Built-in shift only, no shift from the held input.
    startup.poll(0, 60);
    startup.tap(8);
    startup.tap(4);
    startup.expect({2, 1});
    Fixture f;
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
    f.poll(4, 1500);
    f.poll(0, 50);
    f.tap(8);
    f.tap(12);
    f.expect({1, 2});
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
    puts("Controls tests passed");
}
