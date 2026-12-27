#include <Arduino.h>
#include "Bag.h"

void setup() {
    Serial.begin(115200);
    bag::begin();
}

void loop() {
    bag::tick();
    delay(2);
}
