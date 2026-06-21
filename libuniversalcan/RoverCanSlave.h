#pragma once
#include "GenericCan.h"
#include "CommandUtils.h"


//#define DEBUG 1

typedef enum
{
  PING    = 0x0,
  ESTOP   = 0x1,
  TXINT8  = 0x2,
  TXINT16 = 0x3,
  TXFLOAT = 0x4,
  TXDATA  = 0x5,
  BRINT8  = 0xA,
  BRINT16 = 0xB,
  BRFLOAT = 0xC,
  BRDATA  = 0xD,
} CommandID;


class RoverCanSlave {
public:
    RoverCanSlave(uint8_t group_id, uint8_t device_id, GenericCan* can_bus);

    void listen();
    void noBlockListenTick();
    void broadcastDP(int streamID, int channelID, double value);

    // Function pointers for command handlers   
    // void (*handleEStop)() = &RoverCanSlave::handleSimpleCall;
    // void (*handleCalibrate)(int motor_id) = &RoverCanSlave::handleDirectCall;
    // void (*handleSetMotorPosition)(int motor_id, double position) = &RoverCanSlave::handleSetFloatType;
    // void (*handleSetMotorSpeed)(int motor_id, double speed) = &RoverCanSlave::handleSetFloatType;
    // double (*handleGetMotorPosition)(int motor_id) = &RoverCanSlave::handleGetFloatType;
    // double (*handleGetMotorSpeed)(int motor_id) = &RoverCanSlave::handleGetFloatType;
    // void (*handleToggleState)(int motor_id, uint8_t state) = &RoverCanSlave::handleSetter;
    // double (*handleRequestDataPoint)(int streamID, int channelID) = &RoverCanSlave::handleRequest;

    void (*handle_ping)() = &RoverCanSlave::handleSimpleCall;
    void (*handle_estop)() = &RoverCanSlave::handleSimpleCall;
    void (*handle_tx_int8)() = &RoverCanSlave::handleSimpleCall;
    void (*handle_tx_int16)() = &RoverCanSlave::handleSimpleCall;
    void (*handle_tx_float)() = &RoverCanSlave::handleSimpleCall;
    void (*handle_tx_data)() = &RoverCanSlave::handleSimpleCall;
private:    
    uint8_t m_group_id;
    uint8_t m_device_id;
    GenericCan* can;

    static uint16_t generateCanID(uint8_t source, uint8_t dest);
    static void parseCanID(uint16_t can_id, uint8_t* dest_id, uint8_t* source_id);

    //Dummy handlers for uninitialised commands
    static void handleSimpleCall();
    static void handleDirectCall(int target);
    static void handleSetFloatType(int target, double in);
    static double handleGetFloatType(int target);
    static void handleSetter(int target, uint8_t setV);
    static double handleRequest(int streamID, int channelID);


    inline static uint8_t pack4(uint8_t A, uint8_t B);
    inline static void unpack4(uint8_t IN, uint8_t *A, uint8_t *B);
    
};