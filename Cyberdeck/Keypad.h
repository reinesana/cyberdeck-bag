#pragma once
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "Input.h"

namespace keypad {
using namespace bag;
QueueHandle_t presses;
HidKeys keys;
NimBLEClient *client;
bool ready = false;
bool known = false;
NimBLEAddress address;
String candidate;
uint32_t retryAt;

void enqueue(char key) {
    xQueueSend(presses, &key, 0);
}

void report(NimBLERemoteCharacteristic *, uint8_t *data, size_t len, bool) {
    keys.receive(data, len, enqueue);
}

void begin() {
    presses = xQueueCreate(24, sizeof(char));
    NimBLEDevice::init("Cyberdeck");
    NimBLEDevice::setSecurityAuth(true, false, true);
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    client = NimBLEDevice::createClient();
    client->setConnectTimeout(2800);
    Preferences prefs;
    prefs.begin("keypad", false);
    String saved = prefs.getString("addr", "");
    if (saved.length() == 17) {
        address = NimBLEAddress(saved.c_str(), prefs.getUChar("type", 0));
        known = true;
    }
    prefs.end();
}

bool connectPad() {
    if (client->isConnected())
        client->disconnect();
    keys = HidKeys{};
    if (!client->connect(address))
        return false;
    if (client->secureConnection()) {
        auto hid = client->getService(NimBLEUUID(uint16_t(0x1812)));
        if (hid) {
            for (auto c : hid->getCharacteristics(true)) {
                if (c->getUUID() != NimBLEUUID(uint16_t(0x2a4d)) || !c->canNotify())
                    continue;
                auto ref = c->getDescriptor(NimBLEUUID(uint16_t(0x2908)));
                if (ref) {
                    auto type = ref->readValue();
                    if (type.size() >= 2 && type[1] != 1)
                        continue;
                }
                if (c->subscribe(true, report))
                    ready = true;
            }
        }
    }
    if (!ready)
        client->disconnect();
    return ready;
}

// Pairing is initiated and confirmed on the physical bag, not from the network.
bool search() {
    if (client->isConnected()) {
        client->disconnect();
        delay(250);
    }
    ready = known = false;
    auto scan = NimBLEDevice::getScan();
    scan->setActiveScan(true);
    scan->setMaxResults(30);
    auto devices = scan->getResults(4800);
    int strongest = -128;
    candidate = "";
    for (int i = 0; i < devices.getCount(); i++) {
        auto d = devices.getDevice(i);
        if (!d->isAdvertisingService(NimBLEUUID(uint16_t(0x1812))) && d->getAppearance() != 961)
            continue;
        if (d->getRSSI() <= strongest)
            continue;
        strongest = d->getRSSI();
        address = d->getAddress();
        candidate = d->getName().c_str();
        if (!candidate.length())
            candidate = "BLE HID";
        candidate = candidate.substring(0, 18) + " " + address.toString().substr(12).c_str();
    }
    scan->clearResults();
    return candidate.length();
}

bool confirm() {
    candidate = "";
    NimBLEDevice::deleteBond(address);
    if (!connectPad())
        return false;
    Preferences prefs;
    prefs.begin("keypad", false);
    prefs.putString("addr", address.toString().c_str());
    prefs.putUChar("type", address.getType());
    prefs.end();
    known = true;
    return true;
}
} // namespace keypad
