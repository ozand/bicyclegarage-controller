#include "radio.h"
#include <BLE2902.h>
#include <BLEDevice.h>
#include <atomic>
#include <bitset>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
constexpr char Name[] = "BG StickS3";
constexpr char ObcService[] = "d273f680-d548-419d-b9d1-fa0472345229";
constexpr char ObcButtons[] = "d273f681-d548-419d-b9d1-fa0472345229";
constexpr char ObcHaptic[] = "d273f682-d548-419d-b9d1-fa0472345229";
constexpr char ObcInfo[] = "d273f683-d548-419d-b9d1-fa0472345229";
constexpr char RideService[] = "74e40000-aa41-4af6-94fa-3e22de5a7110";
constexpr char RideInput[] = "74e40001-aa41-4af6-94fa-3e22de5a7110";
constexpr char RideEvents[] = "74e40002-aa41-4af6-94fa-3e22de5a7110";
constexpr uint32_t Write = BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR;

struct Packet {
    uint8_t length;
    uint8_t bytes[20];
};
QueueHandle_t incoming;
BLECharacteristic *buttons, *events;
BLE2902 buttonSubscription, eventSubscription;
std::atomic<bool> connected{false}, restart{false};
uint8_t states[256]{};
portMUX_TYPE infoLock = portMUX_INITIALIZER_UNLOCKED;
std::bitset<256> supported;

class Connection : public BLEServerCallbacks {
    void onConnect(BLEServer*) override { connected = true; }
    void onDisconnect(BLEServer*) override {
        connected = false;
        restart = true;
    }
} connection;

class Input : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* characteristic) override {
        const auto value = characteristic->getValue();
        Packet packet{};
        if (!connected || value.empty() || value.size() > sizeof(packet.bytes)) return;
        packet.length = value.size();
        memcpy(packet.bytes, value.data(), value.size());
        // Never block the Bluetooth stack or retain commands across disconnects.
        xQueueSend(incoming, &packet, 0);
    }
} input;

class AppInfo : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* characteristic) override {
        const auto value = characteristic->getValue();
        const auto* p = reinterpret_cast<const uint8_t*>(value.data());
        if (value.size() < 5 || p[0] != 4 || p[1] != 1) return;
        size_t pos = 2;
        for (int i = 0; i < 2; ++i) {
            if (pos >= value.size() || p[pos] > 32) return;
            pos += 1 + p[pos];
        }
        if (pos >= value.size() || value.size() - pos - 1 != p[pos]) return;
        std::bitset<256> ids;
        if (!p[pos]) ids.set();
        while (++pos < value.size()) ids.set(p[pos]);
        portENTER_CRITICAL(&infoLock);
        supported = ids;
        portEXIT_CRITICAL(&infoLock);
    }
} appInfo;

// Arduino-ESP32 2.x reports notification submission synchronously via onStatus.
class Output : public BLECharacteristicCallbacks {
public:
    bool submitted = false;
    void onStatus(BLECharacteristic*, Status status, uint32_t) override {
        submitted = status == Status::SUCCESS_NOTIFY;
    }
} output;

void resetSession() {
    xQueueReset(incoming);
    memset(states, 0, sizeof(states));
    uint8_t idle[] = {1, 1, 0, 2, 0};
    buttons->setValue(idle, sizeof(idle));
    buttonSubscription.setNotifications(false);
    eventSubscription.setNotifications(false);
    portENTER_CRITICAL(&infoLock);
    supported.set(); // OBC assumes all buttons are supported until App Information arrives.
    portEXIT_CRITICAL(&infoLock);
}
} // namespace

static BLECharacteristic* statusChar=nullptr;
void radioStatus(uint8_t flags, uint8_t page, int battery, int gear, int front, int rear) {
    if (!statusChar) return;
    auto field=[](int v){return uint8_t(v<0 || v>254?255:v);};
    uint8_t packet[]={1,flags,page,field(battery),field(gear),field(front),field(rear)};
    statusChar->setValue(packet,sizeof(packet));
}

void radioBegin() {
    incoming = xQueueCreate(12, sizeof(Packet));
    if (!incoming) return;
    BLEDevice::init(Name);
    BLEDevice::setMTU(247);
    auto* server = BLEDevice::createServer();
    server->setCallbacks(&connection);
    auto* obc = server->createService(ObcService);
    buttons = obc->createCharacteristic(ObcButtons, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    buttons->addDescriptor(&buttonSubscription);
    obc->createCharacteristic(ObcHaptic, Write); // Accept and ignore on boards without a haptic motor.
    obc->createCharacteristic(ObcInfo, Write)->setCallbacks(&appInfo);
    obc->start();

    auto* ride = server->createService(RideService);
    ride->createCharacteristic(RideInput, Write)->setCallbacks(&input);
    events = ride->createCharacteristic(RideEvents, BLECharacteristic::PROPERTY_NOTIFY);
    events->addDescriptor(&eventSubscription);
    events->setCallbacks(&output);
    statusChar=ride->createCharacteristic("74e40003-aa41-4af6-94fa-3e22de5a7110", BLECharacteristic::PROPERTY_READ);
    ride->start();
    resetSession();

    // Keep the entire OBC UUID in the primary packet even with a 31-byte limit.
    BLEAdvertisementData primary, scan;
    primary.setFlags(0x06);
    primary.setCompleteServices(BLEUUID(ObcService));
    scan.setName(Name);
    auto* advertising = BLEDevice::getAdvertising();
    advertising->setAdvertisementData(primary);
    advertising->setScanResponseData(scan);
    advertising->start();
}

bool radioConnected() {
    if (restart.exchange(false)) {
        resetSession();
        BLEDevice::startAdvertising();
        return false;
    }
    return connected;
}

bool radioSupports(uint8_t code) {
    portENTER_CRITICAL(&infoLock);
    const bool enabled = supported[code];
    portEXIT_CRITICAL(&infoLock);
    return enabled;
}

void radioValue(uint8_t code, uint8_t value) {
    if (!connected || states[code] == value) return;
    states[code] = value;
    uint8_t packet[] = {1, code, value};
    buttons->setValue(packet, sizeof(packet));
    buttons->notify();
}

void radioButton(uint8_t code, bool down) {
    radioValue(code, down ? 1 : 0);
}

bool radioEventsSubscribed() { return connected && eventSubscription.getNotifications(); }

bool radioEvent(const uint8_t* data, size_t n) {
    if (!connected || !data || !n || n > 20 || !eventSubscription.getNotifications()) return false;
    output.submitted = false;
    events->setValue(const_cast<uint8_t*>(data), n);
    events->notify();
    return output.submitted;
}

bool radioRead(uint8_t* buf, size_t& n) {
    n = 0;
    Packet packet;
    if (!connected || !buf || !xQueueReceive(incoming, &packet, 0) || !connected) return false;
    memcpy(buf, packet.bytes, packet.length);
    n = packet.length;
    return true;
}
