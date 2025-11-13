#pragma once
#include "CanbusController/GenericCan.h"
#include "CommandPacker/CommandUtils.h"
#include <iostream>
#include <array>
#include <map>
#include <cstring>
#include <tuple>

typedef void (*CanCommandHandler)(const uint8_t* payload);

struct MotorState {
    float position = 0.0f;
    float speed = 0.0f;
    bool is_enabled = false;
    bool is_calibrated = false;
    bool has_error = false;
};

namespace CommandByteLayout {
    constexpr uint8_t MOTOR_ID_POS = 4; 
    constexpr uint8_t STATE_BIT_POS = 3;
    constexpr uint8_t ERROR_FLAG_POS = 3;
    constexpr uint8_t UNCALIBRATED_FLAG_POS = 2;
    constexpr uint8_t TOGGLE_FLAG_POS = 1;
}

typedef enum {
    CMD_ESTOP               = 0x0,
    CMD_CALIBRATE_RESET     = 0x1,
    CMD_SET_MOTOR_POSITION  = 0x2,
    CMD_SET_MOTOR_SPEED     = 0x3,
    CMD_TOGGLE_STATE        = 0x4,
    CMD_GET_MOTOR_POSITION  = 0x5,
    CMD_GET_MOTOR_SPEED     = 0x6,
    CMD_BROADCAST_DATAPOINT = 0x7,
    CMD_REQUEST_DATAPOINT   = 0x8
} CommandID;


class SocketCanSlave {
public:
    SocketCanSlave(uint8_t slave_id, GenericCan& can_bus);

    void listen();
    void broadcastDP(int streamID, int channelID);

private:    
    uint8_t m_slave_id;
    WrappedCANBus& can;
    std::map<int, MotorState> m_motors; // state for each motor_id.

    uint16_t generateCanID(uint8_t source, uint8_t dest);
    void parseCanID(uint16_t can_id, uint8_t* dest_id, uint8_t* source_id);

    void (*handleCommand[9])(SocketCanSlave*, CANFrame&, uint8_t);

    //Dummy handlers for uninitialised commands
    static void handleSimpleCall();
    static void handleSetFloatType(double in);
    static double handleGetFloatType();
    static void handleSetter(uint8_t setV);
    static void handleRequest(int streamID, int channelID)
    
    // Internal Command Handlers
    static void handleEStop(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleCalibrate(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleSetMotorPosition(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleSetMotorSpeed(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleToggleState(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleGetMotorPosition(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleGetMotorSpeed(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);
    static void handleRequestDataPoint(SocketCanSlave* instance, CANFrame& msg, uint8_t master_id);

    void sendSimpleAck(uint8_t command_identifier_byte, uint8_t master_id);
    
    void sendStateResponse(uint8_t command_identifier_byte, uint8_t master_id, int motor_id);

    // Sends a response containing motor state and a float value.
    void sendStateAndFloatResponse(uint8_t command_identifier_byte, uint8_t master_id, int motor_id, float value);

    // Helper to construct the state byte for a given motor.
    char buildStateByte(int motor_id);

    
};