#pragma once
#include <stdint.h>
#include <stddef.h>

struct Telemetry {
    enum { missing = -32768 };
    int gear=missing, gears=missing, front=missing, rear=missing;
    int power=missing, cadence=missing, hr=missing, grade10=missing;
    int climbM=missing, ascentM=missing, nextGrade10=missing;
    int draft=missing, position=missing, groupSize=missing, gap10=missing;
    bool paused=false, erg=false, active=false, linked=false, details=false;
    uint32_t last=0, extra=0;

    // A signed target also advertises host mode selection. Never infer a
    // trainer mode change from a local gesture or an unpaired details packet.
    enum { workoutSim = -32767 };
    int trainer=missing;
    bool managed=false, seenBase=false;
    bool legacyKeys() const { return !managed && (!seenBase || (active && details)); }
    int requestedMode=-1;
    uint32_t requestedAt=0;
    bool confirmed() const {
        return requestedMode>=0 && requestedMode==int(erg) && modeRequest()>=0;
    }
    bool structured() const { return trainer!=missing && trainer<0; }
    int targetWatts() const {
        return !erg || trainer==missing ? missing : trainer<0 ? -trainer : trainer;
    }
    int modeRequest() const {
        return trainer==missing || structured() ? -1 : erg ? 0 : 1;
    }
    void clearRide() {
        const bool keep=managed; // A telemetry timeout is not a BLE disconnect.
        *this=Telemetry{};
        managed=keep;
        seenBase=true;
    }

    static int value(const uint8_t* b) { return int16_t(uint16_t(b[0]) | uint16_t(b[1]) << 8); }
    bool receive(const uint8_t* b, size_t n, uint32_t now) {
        if (n != 20 || b[0]!=1 || b[3]!=0 || b[2]>7) return false;
        int x[8];
        for (int i=0;i<8;i++) x[i]=value(b+4+2*i);
        if (b[1]==1) {
            if (erg!=bool(b[2]&4)) trainer=missing;
            active=b[2]&1; paused=b[2]&2; erg=b[2]&4;
            if (!active) clearRide();
            else {
                gear=x[0]; gears=x[1]; front=x[2]; rear=x[3];
                power=x[4]; cadence=x[5]; hr=x[6]; grade10=x[7];
            }
            linked=seenBase=true; last=now;
        } else if (b[1]==2 && active && linked) {
            // Older senders repeated base flags and left offset 18 missing.
            const int v=x[7];
            if (v!=missing && (b[2]!=0 || (erg
                    ? !((v>=50 && v<=1000) || (v<0 && v>workoutSim))
                    : v!=0 && v!=workoutSim))) return false;
            trainer=v;
            if (trainer!=missing) managed=true;
            climbM=x[0]; ascentM=x[1]; nextGrade10=x[2];
            draft=x[3];position=x[4];groupSize=x[5];gap10=x[6];
            details=true;extra=now;
        } else return false;
        return true;
    }
    void expire(uint32_t now) {
        if (linked && now-last>3000) clearRide();
        if (details && now-extra>3000) {
            climbM=ascentM=nextGrade10=draft=position=groupSize=gap10=trainer=missing;
            details=false;
        }
    }
};
