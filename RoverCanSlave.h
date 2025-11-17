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
    GenericCan& can;
    MotorState m_motors[num_motors];

    uint16_t generateCanID(uint8_t source, uint8_t dest);
    void parseCanID(uint16_t can_id, uint8_t* dest_id, uint8_t* source_id);

    //Dummy handlers for uninitialised commands
    static void handleSimpleCall();
    static void handleSetFloatType(double in);
    static double handleGetFloatType() = 0;
    static void handleSetter(uint8_t setV);
    static double handleRequest(int streamID, int channelID) = 0;


    void buildAckCommand(Command &command, uint8_t identifier_byte);
    void buildMotorStateCommand(Command &command, uint8_t identifier_byte, uint8_t motor_id);
    void buildMotorStateCommand(Command &command, uint8_t identifier_byte, uint8_t motor_id, bool toggle_state);  // Sends a response containing motor state and it's toggle state.
    void buildMotorStateCommand(Command &command, uint8_t identifier_byte, uint8_t motor_id, float received_data);  // Sends a response containing motor state and a float value.
    void buildRequestDatapointCommand(Command &command, uint8_t identifier_byte, uint8_t channel_id, float received_data);


    // Helper to construct the state byte for a given motor.
    char buildMotorStateByte(uint8_t motor_id);
    char buildMotorStateByte(uint8_t motor_id, bool toggle_state);

    inline uint8_t packId(uint8_t command_id, uint8_t identifier_id);
    inline void unpackId(uint8_t byte, uint8_t *command_id, uint8_t *identifier_id);
    
};