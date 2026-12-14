#pragma once
#include <cmath>
#include "component.h"

class DcMotor : Component {
    static int16_t gain(float g) { return static_cast<int16_t>(std::lround(g * proto::GAIN_SCALE)); }
public:
    // motor: 1..4 (M1..M4 da shield) | encoderPin: 0..5 (A0..A5)
    DcMotor(Link& l, uint8_t motor, uint8_t encoderPin, float kp, float ki) : Component(l, motor) {
        send(proto::MOTOR_ENC, encoderPin);
        setGains(kp, ki);
    }
    void setGains(float kp, float ki) {
        send(proto::MOTOR_KP, gain(kp));
        send(proto::MOTOR_KI, gain(ki));
    }
    void setSpeed(int16_t ticksPerSec) { send(proto::MOTOR_SPEED, ticksPerSec); }
    void stop() { setSpeed(0); }
};