#pragma once
#include "component.h"

class Led : Component {
public:
    Led(Link& l, uint8_t pin) : Component(l, pin) {}
    void set(uint8_t v) { send(proto::LED, v); }
    void on()  { set(255); }
    void off() { set(0); }
};