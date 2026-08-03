#include "RoverCanSlave.h"

#ifdef __AVR__
#include <string.h>
#else
#include <cstring>
#endif

namespace {

constexpr uint16_t kStandardCanIdMask = 0x7FF;
constexpr uint8_t kPayloadLength = 8;

}  // namespace

RoverCanSlave::RoverCanSlave(GenericCan* can_bus)
    : can(can_bus) {}

void RoverCanSlave::listen() {
    if (can == nullptr) {
        return;
    }

    dispatch(can->readMSG());
}

void RoverCanSlave::noBlockListenTick() {
    if (can == nullptr || !can->available()) {
        return;
    }

    dispatch(can->readMSG());
}

void RoverCanSlave::dispatch(const CANFrame& frame) {
    uint8_t group_id = 0;
    uint8_t device_id = 0;
    uint8_t command_id = 0;
    parse_can_id(
        static_cast<uint16_t>(frame.can_id & kStandardCanIdMask),
        &group_id,
        &device_id,
        &command_id
    );

    const CommandID command = static_cast<CommandID>(command_id);

    if (command == PING) {
        (*handle_ping)();
        return;
    }

    if (command == ESTOP) {
        (*handle_estop)();
        return;
    }

    // All typed and raw-data commands occupy the complete classic CAN payload.
    // Reject short frames rather than decoding bytes that were never received.
    if (frame.can_dlc < kPayloadLength) {
        return;
    }

    switch (command) {
        case TXINT8: {
            int8_t values[8] = {};
            memcpy(values, frame.data, sizeof(values));
            (*handle_tx_int8)(device_id, values);
            break;
        }

        case TXINT16: {
            int16_t values[4] = {};
            memcpy(values, frame.data, sizeof(values));
            (*handle_tx_int16)(device_id, values);
            break;
        }

        case TXFLOAT: {
            float values[2] = {};
            memcpy(values, frame.data, sizeof(values));
            (*handle_tx_float)(device_id, values);
            break;
        }

        case TXDATA:
        case TXDATA2: {
            uint8_t values[8] = {};
            memcpy(values, frame.data, sizeof(values));
            if (command == TXDATA) {
                (*handle_tx_data)(device_id, values);
            } else {
                (*handle_tx_data2)(device_id, values);
            }
            break;
        }

        default:
            break;
    }
}

uint16_t RoverCanSlave::generate_can_id(
    uint8_t group_id,
    uint8_t device_id,
    uint8_t command_id
) {
    return static_cast<uint16_t>(
        ((group_id & 0x03) << 9) |
        ((device_id & 0x1F) << 4) |
        (command_id & 0x0F)
    );
}

void RoverCanSlave::parse_can_id(
    uint16_t can_id,
    uint8_t* group_id,
    uint8_t* device_id,
    uint8_t* command_id
) {
    if (group_id != nullptr) {
        *group_id = (can_id >> 9) & 0x03;
    }
    if (device_id != nullptr) {
        *device_id = (can_id >> 4) & 0x1F;
    }
    if (command_id != nullptr) {
        *command_id = can_id & 0x0F;
    }
}

int RoverCanSlave::br_data(
    uint8_t group_id,
    uint8_t device_id,
    const uint8_t data[8]
) {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        generate_can_id(group_id, device_id, BRDATA),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

int RoverCanSlave::br_data2(
    uint8_t group_id,
    uint8_t device_id,
    const uint8_t data[8]
) {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        generate_can_id(group_id, device_id, BRDATA2),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

void RoverCanSlave::handle_simple_call() {}

void RoverCanSlave::handle_tx_int8_call(uint8_t, int8_t[8]) {}

void RoverCanSlave::handle_tx_int16_call(uint8_t, int16_t[4]) {}

void RoverCanSlave::handle_tx_float_call(uint8_t, float[2]) {}

void RoverCanSlave::handle_tx_data_call(uint8_t, uint8_t[8]) {}
