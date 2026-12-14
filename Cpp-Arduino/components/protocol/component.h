#pragma once
#include "linkwin.h"

class Component {
    Link& link;
    uint8_t pin;
protected:
    Component(Link& l, uint8_t p) : link(l), pin(p) {}
    void send(proto::Type t, int16_t value) { link.send(proto::make(t, pin, value)); }
};