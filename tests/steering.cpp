#include "steering.h"
#include <assert.h>
#include <stdio.h>

struct Rig {
    Steering control;
    uint32_t now = 0;
    bool manual = false;
    int passes = 0, outputs = 0, last = 0;

    void step(float rate, uint32_t ms = 10) {
        now += ms;
        const int command = control.update(now, rate + 0.6f, manual);
        if (command == Steering::None) return;
        if (command == Steering::Pass) {
            assert(!manual);
            ++passes;
        } else {
            assert(command >= -100 && command <= 100);
            last = command;
            ++outputs;
        }
    }

    void feed(float rate, int ticks) {
        while (ticks-- > 0) step(rate);
    }

    void calibrate() {
        feed(0, 115);
        assert(control.ready);
    }
};

int main() {
    Rig bike;
    bike.now = UINT32_MAX - 500;
    bike.feed(0, 80);
    bike.step(60);
    bike.feed(0, 80);
    assert(!bike.control.ready);
    bike.calibrate();
    bike.feed(0.7f, 6000);
    for (int i = 0; i < 400; ++i) bike.step(i % 2 ? 18.0f : -18.0f);
    bike.feed(0, 50);
    assert(bike.passes == 0 && bike.outputs == 0);
    bike.control.reset();
    assert(!bike.control.ready);
    bike.calibrate();

    bike.feed(65, 20);
    bike.feed(0, 500);
    bike.feed(40, 10);
    assert(bike.passes == 1);
    bike.feed(-85, 20);
    bike.feed(0, 50);
    assert(bike.passes == 1);
    bike.feed(-65, 20);
    assert(bike.passes == 2);

    Rig sensitive;
    sensitive.control.thresholdDeg = 15;
    sensitive.calibrate();
    sensitive.feed(60, 20);
    sensitive.feed(0, 50);
    assert(sensitive.passes == 0);
    sensitive.feed(60, 15);
    assert(sensitive.passes == 1);
    sensitive.step(0, 250);
    assert(!sensitive.control.ready);
    sensitive.calibrate();
    sensitive.feed(6, 300);
    sensitive.feed(60, 10);
    assert(sensitive.passes == 1);

    Rig manual;
    manual.manual = true;
    manual.calibrate();
    manual.feed(15, 10);
    manual.feed(0, 35);
    assert(!manual.outputs);
    manual.feed(60, 20);
    manual.feed(0, 30);
    assert(manual.last == 100 && manual.outputs <= 6);
    manual.feed(-60, 20);
    manual.feed(0, 50);
    assert(manual.last == 0);
    manual.feed(-65, 20);
    manual.feed(0, 30);
    assert(manual.last == -100);
    manual.step(0, 250);
    assert(manual.last == 0 && !manual.control.ready);
    manual.calibrate();
    manual.feed(60, 20);
    manual.step(NAN);
    assert(manual.last == 0 && !manual.control.ready);
    manual.calibrate();
    manual.feed(-60, 20);
    manual.manual = false;
    manual.step(0);
    assert(manual.last == 0 && !manual.control.ready);
    puts("Steering tests passed");
}
