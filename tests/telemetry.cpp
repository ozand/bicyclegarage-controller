#include "telemetry.h"
#include <assert.h>
#include <stdio.h>

// Frozen wire examples from python scripts/producer.py. The independent sender
// and firmware must agree on field order, sign, units and missing values.
int main() {
    uint8_t base[20] = {1,1,1,0,13,0,20,0,50,0,20,0,187,0,82,0,148,0,224,255};
    uint8_t extra[20] = {1,2,0,0,128,12,22,1,84,0,24,0,3,0,8,0,24,0,0,128};
    Telemetry t;
    // OpenBikeControl clients do not write extension packets.
    t.expire(8000);
    assert(!t.linked && !t.active && t.gear == Telemetry::missing && t.legacyKeys());
    assert(!t.receive(extra, sizeof extra, 8100));
    assert(!t.receive(base, 19, 8100));
    assert(!t.receive(base, 21, 8100));
    assert(t.receive(base, sizeof base, 8200));
    assert(t.linked && t.active && !t.erg && !t.paused && !t.details);
    assert(t.gear == 13 && t.gears == 20 && t.front == 50 && t.rear == 20);
    assert(t.power == 187 && t.cadence == 82 && t.hr == 148 && t.grade10 == -32);
    assert(t.receive(extra, sizeof extra, 8300));
    assert(t.details && t.climbM == 3200 && t.ascentM == 278 && t.nextGrade10 == 84);
    assert(t.draft == 24 && t.position == 3 && t.groupSize == 8 && t.gap10 == 24);

    for (unsigned i = 0; i < 4; ++i) {
        const uint8_t saved = base[i];
        base[i] = 255;
        assert(!t.receive(base, sizeof base, 9000));
        assert(t.last == 8200 && t.active && t.gear == 13);
        base[i] = saved;
    }

    base[2] = 7;
    base[14] = 0;
    base[15] = 128;
    assert(t.receive(base, sizeof base, 9800));
    assert(t.paused && t.erg && t.cadence == Telemetry::missing);
    t.expire(11300);
    assert(t.details);
    t.expire(11301);
    assert(t.linked && t.gear == 13 && !t.details && t.climbM == Telemetry::missing);
    t.expire(12801);
    assert(!t.linked && !t.active && t.front == Telemetry::missing);

    assert(t.receive(base, sizeof base, UINT32_MAX - 100));
    t.expire(50);
    assert(t.linked);
    extra[16] = 232;
    extra[17] = 255;
    assert(t.receive(extra, sizeof extra, 50));
    assert(t.gap10 == -24);
    base[2] = 0;
    assert(t.receive(base, sizeof base, 100));
    assert(t.linked && !t.active && !t.details && t.power == Telemetry::missing);
    assert(!t.receive(extra, sizeof extra, 120) && !t.legacyKeys());
    // A hold requests the opposite mode, but only host packets can change it.
    base[2]=1;
    assert(t.receive(base,20,200));
    assert(t.receive(extra,20,201));
    assert(!t.managed && t.modeRequest()==-1 && t.legacyKeys()); // legacy sender
    auto target = [&](int v, uint32_t now) {
        extra[18]=uint8_t(v);
        extra[19]=uint8_t(uint16_t(v)>>8);
        return t.receive(extra,20,now);
    };
    assert(target(0,202));
    assert(t.managed && t.modeRequest()==1 && !t.erg && t.targetWatts()==Telemetry::missing);
    t.requestedMode=t.modeRequest();
    assert(!t.confirmed() && !t.legacyKeys());
    assert(!target(160,203) && !t.erg);
    base[2]=5;
    assert(t.receive(base,20,210) && t.erg && t.modeRequest()==-1);
    assert(!t.confirmed()); // need target as well as ERG flag
    assert(!target(0,211) && !target(49,212) && !target(1001,213));
    assert(target(50,214) && target(1000,215) && target(160,216));
    assert(t.targetWatts()==160 && t.modeRequest()==0 && t.power==187 && t.confirmed());
    t.requestedMode=t.modeRequest();
    extra[2]=1;
    assert(!target(170,217) && t.targetWatts()==160);
    extra[2]=0;
    assert(target(170,218) && t.targetWatts()==170);
    assert(target(-205,219) && t.targetWatts()==205 && t.structured() && t.modeRequest()==-1);
    assert(!target(Telemetry::workoutSim,220));
    base[2]=1;
    assert(t.receive(base,20,230) && t.targetWatts()==Telemetry::missing);
    assert(target(Telemetry::workoutSim,231) && t.structured() && t.modeRequest()==-1);
    assert(!t.confirmed()); // structured SIM does not acknowledge a free ride request
    assert(target(0,232) && t.modeRequest()==1 && t.confirmed());
    assert(t.receive(base,20,2500));
    t.expire(3233);
    assert(t.active && t.managed && t.modeRequest()==-1);
    t.expire(5501);
    assert(!t.active && t.managed && t.modeRequest()==-1 && !t.legacyKeys() && t.requestedMode<0);
    puts("Telemetry tests passed");
}
