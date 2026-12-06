#include <universalcan/RoverCanSlave.h>
#include <universalcan/CanID.h>
#include <universalcan/CanTypes.h>

#ifdef __AVR__
#include <string.h>
#else
#include <cstring>
#endif

namespace {

constexpr uint8_t kPayloadLength = 8;
static_assert(sizeof(float) == 4, "CAN protocol requires 32-bit floats");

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
    const Header header = HeaderUtils::decode(
        static_cast<uint16_t>(frame.can_id & HeaderMask::NoMask)
    );

    const CommandID::Value command = static_cast<CommandID::Value>(header.command_id);

    if (command == CommandID::Ping) {
        (*handle_ping)();
        return;
    }

    if (command == CommandID::EStop) {
        (*handle_estop)();
        return;
    }

    // All typed and raw-data commands occupy the complete classic CAN payload.
    // Reject short frames rather than decoding bytes that were never received.
    if (frame.can_dlc < kPayloadLength) {
        return;
    }

    switch (command) {
        case CommandID::TxInt8: {
            int8_t values[8] = {};
            memcpy(values, frame.data, sizeof(values));
            (*handle_tx_int8)(header.device_id, values);
            break;
        }

        case CommandID::TxInt16: {
            int16_t values[4] = {};
            memcpy(values, frame.data, sizeof(values));
            (*handle_tx_int16)(header.device_id, values);
            break;
        }

        case CommandID::TxFloat: {
            float values[2] = {};
            memcpy(values, frame.data, sizeof(values));
            (*handle_tx_float)(header.device_id, values);
            break;
        }

        case CommandID::TxData:
        case CommandID::TxData2: {
            uint8_t values[8] = {};
            memcpy(values, frame.data, sizeof(values));
            if (command == CommandID::TxData) (*handle_tx_data)(header.device_id, values);
            else if (command == CommandID::TxData2) (*handle_tx_data2)(header.device_id, values);
            break;
        }

        default:
            break;
    }
}

int RoverCanSlave::br_int8(
    uint8_t group_id,
    uint8_t device_id,
    const int8_t data[8]
) const {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        HeaderUtils::encode(Header{
            group_id,
            device_id,
            static_cast<uint8_t>(CommandID::BrInt8)
        }),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

int RoverCanSlave::br_int16(
    uint8_t group_id,
    uint8_t device_id,
    const int16_t data[4]
) const {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        HeaderUtils::encode(Header{
            group_id,
            device_id,
            static_cast<uint8_t>(CommandID::BrInt16)
        }),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

int RoverCanSlave::br_float(
    uint8_t group_id,
    uint8_t device_id,
    const float data[2]
) const {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        HeaderUtils::encode(Header{
            group_id,
            device_id,
            static_cast<uint8_t>(CommandID::BrFloat)
        }),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

int RoverCanSlave::br_data(
    uint8_t group_id,
    uint8_t device_id,
    const uint8_t data[8]
) const {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        HeaderUtils::encode(Header{
            group_id,
            device_id,
            static_cast<uint8_t>(CommandID::BrData)
        }),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

int RoverCanSlave::br_data2(
    uint8_t group_id,
    uint8_t device_id,
    const uint8_t data[8]
) const {
    if (can == nullptr || data == nullptr) {
        return 0;
    }

    return can->writeMSG(
        HeaderUtils::encode(Header{
            group_id,
            device_id,
            static_cast<uint8_t>(CommandID::BrData2)
        }),
        reinterpret_cast<const char*>(data),
        kPayloadLength
    );
}

void RoverCanSlave::handle_simple_call() {}
void RoverCanSlave::handle_tx_int8_call(uint8_t, const int8_t[8]) {}
void RoverCanSlave::handle_tx_int16_call(uint8_t, const int16_t[4]) {}
void RoverCanSlave::handle_tx_float_call(uint8_t, const float[2]) {}
void RoverCanSlave::handle_tx_data_call(uint8_t, const uint8_t[8]) {}
