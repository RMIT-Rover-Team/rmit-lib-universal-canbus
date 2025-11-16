#pragma once
#include "CanbusController/GenericCan.h"
#include "CommandPacker/CommandUtils.h"
#include <iostream>
#include <cstring>



constexpr int num_motors = 4;
constexpr int num_commands = 9;

struct MotorState {
    float position = 0.0f;
    float speed = 0.0f;
    bool is_enabled = false;
    bool is_calibrated = false;
    bool has_error = false;
};

namespace CANResponseFrame {
    constexpr uint8_t CMD_MASK = 0x0F;
    constexpr uint8_t ID_MASK = 0x0F;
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


class RoverCanSlave {
public:
    RoverCanSlave(uint8_t slave_id, GenericCan& can_bus);

    void listen();
    void broadcastDP(int streamID, int channelID, double value);

    // Function pointers for command handlers   
    void (*handleEStop)() = &RoverCanSlave::handleSimpleCall;
    void (*handleCalibrate)(int motor_id) = &RoverCanSlave::handleSimpleCall;
    void (*handleSetMotorPosition)(int motor_id, double position) = &RoverCanSlave::handleSetFloatType;
    void (*handleSetMotorSpeed)(int motor_id, double speed) = &RoverCanSlave::handleSetFloatType;
    double (*handleGetMotorPosition)(int motor_id) = &RoverCanSlave::handleGetFloatType;
    double (*handleGetMotorSpeed)(int motor_id) = &RoverCanSlave::handleGetFloatType;
    void (*handleToggleState)(int motor_id, uint8_t state) = &RoverCanSlave::handleSetter;
    double (*handleRequestDataPoint)(int streamID, int channelID) = &RoverCanSlave::handleRequest;

private:    
    uint8_t m_slave_id;
    WrappedCANBus& can;
    std::map<int, MotorState> m_motors; // state for each motor_id.

    uint16_t generateCanID(uint8_t source, uint8_t dest);
    void parseCanID(uint16_t can_id, uint8_t* dest_id, uint8_t* source_id);


    //Dummy handlers for uninitialised commands
    static void handleSimpleCall();
    static void handleSetFloatType(double in);
    static double handleGetFloatType() = 0;
    static void handleSetter(uint8_t setV);
    static double handleRequest(int streamID, int channelID) = 0;

    void sendSimpleAck(uint8_t command_identifier_byte, uint8_t master_id);
    
    void sendStateResponse(uint8_t command_identifier_byte, uint8_t master_id, int motor_id);

    // Sends a response containing motor state and a float value.
    void sendStateAndFloatResponse(uint8_t command_identifier_byte, uint8_t master_id, int motor_id, float value);

    // Helper to construct the state byte for a given motor.
    char buildStateByte(int motor_id);

    
};