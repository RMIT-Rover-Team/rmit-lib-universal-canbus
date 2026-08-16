#pragma once
#include <stdint.h>

#include "CanTypes.h"
#include "CanUtils.h"
#include "GenericCan.h"

class RoverCanSlave {
public:
  RoverCanSlave(GenericCan* can_bus);

  void listen();
  void noBlockListenTick();

  // Function pointers for command handlers   
  // void (*handleEStop)() = &RoverCanSlave::handleSimpleCall;
  // void (*handleCalibrate)(int motor_id) = &RoverCanSlave::handleDirectCall;
  // void (*handleSetMotorPosition)(int motor_id, double position) = &RoverCanSlave::handleSetFloatType;
  // void (*handleSetMotorSpeed)(int motor_id, double speed) = &RoverCanSlave::handleSetFloatType;
  // double (*handleGetMotorPosition)(int motor_id) = &RoverCanSlave::handleGetFloatType;
  // double (*handleGetMotorSpeed)(int motor_id) = &RoverCanSlave::handleGetFloatType;
  // void (*handleToggleState)(int motor_id, uint8_t state) = &RoverCanSlave::handleSetter;
  // double (*handleRequestDataPoint)(int streamID, int channelID) = &RoverCanSlave::handleRequest;

  void (*handle_ping)() = &RoverCanSlave::handle_simple_call;
  void (*handle_estop)() = &RoverCanSlave::handle_simple_call;
  void (*handle_tx_int8)(uint8_t device_id, int8_t nums[8]) = &RoverCanSlave::handle_tx_int8_call;
  void (*handle_tx_int16)(uint8_t device_id, int16_t nums[4]) = &RoverCanSlave::handle_tx_int16_call;
  void (*handle_tx_float)(uint8_t device_id, float nums[2]) = &RoverCanSlave::handle_tx_float_call;
  void (*handle_tx_data)(uint8_t device_id, uint8_t nums[8]) = &RoverCanSlave::handle_tx_data_call;
  void (*handle_tx_data2)(uint8_t device_id, uint8_t nums[8]) = &RoverCanSlave::handle_tx_data_call;

  int br_data(uint8_t group_id, uint8_t device_id, const uint8_t data[8]);
  int br_data2(uint8_t group_id, uint8_t device_id, const uint8_t data[8]);

private:
  GenericCan* can;

  void dispatch(const CANFrame& frame);

  static uint16_t generate_can_id(uint8_t group_id, uint8_t device_id, uint8_t command_id);
  static void parse_can_id(uint16_t can_id, uint8_t* group_id, uint8_t* device_id, uint8_t* command_id);

  //Dummy handlers for uninitialised commands
  static void handle_simple_call();
  static void handle_tx_int8_call(uint8_t device_id, int8_t numbers[8]);
  static void handle_tx_int16_call(uint8_t device_id, int16_t numbers[4]);
  static void handle_tx_float_call(uint8_t device_id, float numbers[2]);
  static void handle_tx_data_call(uint8_t device_id, uint8_t numbers[8]);
};
