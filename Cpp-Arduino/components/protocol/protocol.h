#pragma once // evita dupla compilação do arquivo
#include <stdint.h>

namespace proto{    // criando namespace custom

    constexpr uint8_t SYNC = 0xAA;  // byte marcador de início de mensagem, mantem o sincronismo
    contextpr float GAIN_SCALE = 1000.0f; // escala para o ganho do PID, para não usar float na transmissão serial

    enum Type : uint8_t { LED = 1, SERVO, MOTOR_SPEED, MOTOR_KP, MOTOR_KI, MOTOR_ENC }; // lista dos tipos de componentes

    #pragma pack(push, 1) // evita padding na struct, para a concordancia do tamanho da mensagem
    struct Msg {    // mensagem de 5 bytes na ordem de stream do serial
        uint8_t sync, type, pin;    // crc = checksum para verificar erro
        uint16_t value;
        uint8_t crc;
    };
    #pragma pack(pop) // volta ao padding default
    static_assert(sizeof(Msg) == 6, "Msg com padding"); //verifica se foi feito padding na mensagem

    // calcula o crc fazendo XOR nos bytes
    // inline permite definir uma função sem que ocorra definição multipla
    inline uint8_t checksum(const Msg& m) { return m.sync ^ m.type ^ m.pin ^ m.value ^ (m.value >> 8); }

    // construção da mensagem
    inline Msg make(uint8_t type, uint8_t pin, uint16_t value) {
        Msg m{SYNC, type, pin, value, 0};
        m.crc = checksum(m);
        return m;
    }
}