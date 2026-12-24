#include <M5Unified.h>
#include "controls.h"
#include "display.h"
#include "radio.h"
#include "steering.h"
#include "telemetry.h"
#include "voice.h"

#ifndef BG_DOUBLE_MS
#define BG_DOUBLE_MS 260
#endif
#ifndef BG_DIM_SECONDS
#define BG_DIM_SECONDS 40
#endif
#ifndef BG_MANUAL_STEER
#define BG_MANUAL_STEER 0
#endif
#ifndef BG_EXTERNAL_UP
#define BG_EXTERNAL_UP -1
#endif
#ifndef BG_EXTERNAL_DOWN
#define BG_EXTERNAL_DOWN -1
#endif
static_assert(BG_DOUBLE_MS>=150 && BG_DOUBLE_MS<=500,"Double click window must be 150-500 ms");
static Controls keys;
static Steering steering;
static Telemetry ride;
static int page=0, battery=-1;
static bool connected=false, workout=false, armed=false;
static uint8_t pressed=0;
static uint32_t pressAt=0, activity=0, noticeAt=0;
static const char* notice="";
static void show(const char* s) { notice=s; noticeAt=millis(); }
static bool event(uint8_t op,int val) {
    const uint8_t packet[]={1,op,uint8_t(val)};
    return ride.active && radioEvent(packet,sizeof(packet));
}
static void sendAction(uint8_t a) {
    if (!a) return;
    activity=millis();
    if (a==0xe0) { page=(page+1)%4; keys=Controls{}; armed=false; return; }
    if (a==0xe1) { steering.reset(); show("Hold still"); return; }
    if (a==0xe3) { workout=!workout; show(workout?"Workout":"Ride mode");return; }
    if (!connected) { show("Connect BLE"); return; }
    if (a==0xe2) { show(event(3,1)?"Pass":"No extension");return; }
    if (a==1 || a==2 || a==0x11 || a==0x12) {
        const bool front=a>2, harder=a&1;
        if (ride.active && radioEventsSubscribed()) {
            if (ride.erg) { show("ERG active");return; }
            if (event(front?2:1,harder?1:-1)) {
                show(front?(harder?"Front +":"Front -"):(harder?"Rear +":"Rear -"));
            } else show("Link busy");
            return;
        }
        // Standard OBC direct chainring selection for a two-ring drivetrain.
        if (front) {
            if (!radioSupports(4)) {show("No front gear");return;}
            radioValue(4,harder?3:2);
            show(harder?"Big ring":"Small ring");
            return;
        }
        show(harder?"Shift +":"Shift -");
    }
    if (!radioSupports(a)) {show("Unsupported");return;}
    if (pressed) radioButton(pressed,false);
    radioButton(a,true);pressed=a;pressAt=millis();
}

void setup() {
    auto cfg=M5.config();
    cfg.internal_spk=false; cfg.internal_mic=true; cfg.internal_imu=true;
    M5.begin(cfg);
    displayBegin();
    for (int pin : {BG_EXTERNAL_UP,BG_EXTERNAL_DOWN}) if(pin>=0) pinMode(pin,INPUT_PULLUP);
    displayRide(ride,0,false,-1,false,"Starting");
    radioBegin();
    activity=millis();
}

void loop() {
    M5.update();
    const uint32_t now=millis();
    const bool link=radioConnected();
    if (link!=connected) {
        connected=link; ride=Telemetry{}; keys=Controls{}; pressed=0;
        armed=false; steering.reset();activity=now;workout=false;page=0;notice="";
    }
    uint8_t buf[20];size_t n=0;
    while (radioRead(buf,n)) ride.receive(buf,n,now);
    ride.expire(now);
    if (pressed && now-pressAt>=50) {radioButton(pressed,false);pressed=0;}
    const bool face=M5.BtnA.isPressed(),side=M5.BtnB.isPressed();
    const bool up=BG_EXTERNAL_UP>=0 && !digitalRead(BG_EXTERNAL_UP);
    const bool down=BG_EXTERNAL_DOWN>=0 && !digitalRead(BG_EXTERNAL_DOWN);
    if(face||side||up||down) activity=now;
    if (!face && !side) armed=true;
    keys.doubleMs=BG_DOUBLE_MS;
    const char* hint="";
    uint8_t voice=voiceUpdate(page==3 && armed,face,side,hint);
    if (armed) sendAction(page==3?voice:keys.update(now,face,side,workout||ride.erg,ride.paused,up,down));
    static uint32_t imuAt=0,paintAt=0,battAt=0;
    if (connected && now-imuAt>=10 && page!=3 && armed) {
        imuAt=now;
        float ax,ay,az,gx,gy,gz;
        if(M5.Imu.getAccel(&ax,&ay,&az)&&M5.Imu.getGyro(&gx,&gy,&gz)){
            float norm=sqrtf(ax*ax+ay*ay+az*az);
            float yaw=norm>0.75f && norm<1.25f?-(ax*gx+ay*gy+az*gz)/norm:NAN;
            int cmd=steering.update(now,yaw,BG_MANUAL_STEER);
            if(cmd==Steering::Pass) sendAction(0xe2);
            else if(cmd!=Steering::None && !event(4,cmd) && !ride.linked && radioSupports(0x1b))
                radioValue(0x1b,uint8_t(128+cmd*40/100));
        }
    }
    if (!battAt || now-battAt>10000) {
        battAt=now;battery=M5.Power.getBatteryLevel();
    }
    if(now-paintAt>=200) {
        paintAt=now;
        const bool low=battery>=0 && battery<=10;
        const bool dim=BG_DIM_SECONDS>0 && now-activity>BG_DIM_SECONDS*1000u && !ride.active;
        M5.Display.setBrightness(dim?18:low?52:145);
        const bool waiting = !keys.externalReady && (up || down);
        const char* msg=page==3?hint:waiting?(up && down?"Release G5+G6":up?"Release G5":"Release G6"):
            now-noticeAt<1300 && *notice?notice:low?"Low battery":
            connected&&!ride.linked?"OBC only":connected&&!ride.active?"Ready":"";
        displayRide(ride,page,connected,battery,workout||ride.erg,msg);
        if(connected) radioStatus(ride.linked | (ride.active<<1) | (steering.ready<<2) |
           ((M5.Display.width()==240 && M5.Display.height()==135)<<3) | (ride.details<<4) |
           (M5.Mic.isEnabled()<<5),page,battery,ride.gear,ride.front,ride.rear);
    }
    delay(5);
}
