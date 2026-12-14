#include <Servo.h>
#include <AFMotor.h>
#include "protocol.h"

using namespace proto;  

// ----------- Servos ----------------

Servo servos[MAX_SERVOS];
uint8_t servoPins[MAX_SERVOS];
uint8_t servoCount = 0;

// função de atuação dos servos
void moveServo(uint8_t pin, uint8_t angle) {
    for (uint8_t i = 0; i < servoCount; i++)
        if (servoPins[i] == pin) {servos[i].write(angle); return; }
    if (servoCount < MAX_SERVOS) {
        servoPins[servoCount] = pin;
        servos[servoCount].attach(pin);
        servos[servoCount++].write(angle);
    }
}

// ----------- Motores DC ----------------
constexpr uint8_t NUM_MOTORS = 4;
constexpr uint16_t TS_MS = 50; // tempo de amostragem do PID em ms

AF_DCMotor motors[NUM_MOTORS] = {AF_DCMotor(1), AF_DCMotor(2), AF_DCMotor(3), AF_DCMotor(4)};

struct Ctl { float kp, ki, integral; int1_t setpoint; };
Ctl ctl[NUM_MOTORS];

volatile uint16_t ticks[NUM_MOTORS]; // ticks do encoder
uint8_t encMask[NUM_MOTORS];         // bit do encoder de cada motor na porta C
uint8_t lastC;

ISR(PCINT1_vect) {
    uint8_t now = PINC, rising = now & ~lastC;
    lastC = now;
    for (uint8_t i = 0; i < NUM_MOTORS; i++) 
        if (rising & encMask[i]) ticks[i]++;
}

void dc_control() {     //PI de controle dos motores DC
    for (uint8_t i = 0; i < NUM_MOTORS; i++) {
        noInterrupts();
        uint16_t n = ticks[i];
        ticks[i] = 0;
        interrupts();

        Ctl& c = ctl[i];
        if (!c.setpoint || !encMask[i]) continue; // motor desligado ou sem encoder

        float err = abs(c.setpoint) - n * (1000.0f / TS_MS); // erro de velocidade
        c.integral = contrain(c.integral + c.ki * err * TS_MS / 1000.0f, 0, 255); // integral do erro
        motors[i].setSpeed(constrain(c.kp * err + c.integral, 0, 255)); // calcula a saída do PI
    }  
}

void motorMsg(const Msg& m) {
    if (m.pin < 1 || m.pin > NUM_MOTORS) return;
    uint8_t i = m.pin - 1;
    Ctl& c = ctl[i];
    switch (m.type) {
        case MOTOR_KP: c.kp = m.value / GAIN_SCALE; break;
        case MOTOR_KI: c.ki = m.value / GAIN_SCALE; break;
        case MOTOR_ENC:
            if ((uint16_t)m.value > 5) return;
            encMask[i] = _BV(m.value);
            pinMode(A0 + m.value, INPUT_PULLUP);
            lastC = PINC;
            PCMSK1 |= encMask[i];
            PCICR |= _BV(PCIE1);
            break;
        case MOTOR_SPEED:
            c.setpoint = m.value;
            if (!m.value) { c.integral = 0; motors[i].setSpeed(0); }
            motors[i].run(m.value > 0 ? FORWARD : m.value < 0 ? BACKWARD : RELEASE);
            break;
    }
}


void handle(const Msg& m) {
    switch (m.type) {
        case LED:
            pinMode(m.pin, OUTPUT);
            analogWrite(m.pin, m.value);
            break;
        case SERVO:
            moveServo(m.pin, m.value);
            break;
        default:
            motorMsg(m);
    }
}

void setup () { 
    Serial.begin(115200); 
}

void loop() {
    // static = mantem valor da variável entre ciclos do loop
    static Msg m;
    static uint8_t n = 0;   //bytes recebidos na mensagem
    static uint32_t t0 = 0;

    while (Serial.available()) {    // verifica sem tem algo no buffer
        uint8_t b = Serial.read();  //lê UM byte do buffer
        if (n == 0 && b != SYNC) continue;  //descarta o byte lido se estiver no início e não for SYNC
        reinterpret_cast<uint8_t*>(&m)[n++] = b;    //grava o byte na mensagem, reinterpret_cast trata o struct como um vet de bytes
        if (n == sizeof m) {    //verifica se terminou a mensagem
            n = 0;
            if (m.crc == checksum(m)) handle(m);    //verifica se o crc bate com o recebido
        }
    }

    uint32_t now = millis();
    if (now - t0 >= TS_MS) {   //tempo de amostragem
        t0 = now;
        dc_control();
    }
}


