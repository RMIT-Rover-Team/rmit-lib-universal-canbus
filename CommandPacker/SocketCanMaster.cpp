// to do
// change naming of some variables
// make test cases
// fill out all identifier ids
// add validation?
// fix reads to actually work properly instead of just reading every output.


#include "../CanbusController/SocketCanWrapper.h";
#include <iostream>
#include <utility>
#include <tuple>
#include <cstring>

#define MASTER_CAN_ID 0

struct ReceivedState {
    int motor_id;
    bool error_flag;
    bool uncallibrated_flag;
};

struct Datapoint {
    int stream_id;
    int channel_id;
};

namespace CommandByteLayout {
    constexpr uint8_t MOTOR_ID_POS = 4;
    constexpr uint8_t STATE_BIT_POS = 3;
}

class SocketCanMaster {
    public:
        uint16_t generateCanID(uint8_t source, uint8_t dest){
            uint16_t canID = 0;
            canID |= (dest & 0x3f) << 6;
            canID |= (source & 0x3f);
            return canID;
        }

        bool EStop() {
            // WRITE MSG
            bool state = true;
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x0;
            uint8_t identifier_id = 0x1;

            std::array<char, 8> estop_command = buildCommand(command_id, identifier_id);
            can.writeMSG(broadcast_can_id, estop_command.data(), estop_command.size());

            // READ MSG
            CANFrame receivedMSG = can.readMSG();

            uint16_t expected_response_can_id = generateCanID(1, MASTER_CAN_ID);
            char expected_response_data[8] = {0};
            expected_response_data[0] = (command_id << 4) | identifier_id;
            expected_response_data[1] = (0xff);

            if (receivedMSG.can_id != expected_response_can_id) {  // should receive correct source and destination
                state = false;
            }
            
            if (receivedMSG.data != expected_response_data) {  // should receive correct msg data
                state = false;
            }

            return state;
        }   

        bool Callibrate(int motor_id) {
            // WRITE MSG
            bool state = true;
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x1;
            uint8_t identifier_id = 0x1;

            std::array<char, 8> callibrate_command = buildCommand(command_id, identifier_id);
            addMotorId(callibrate_command, motor_id);
            can.writeMSG(broadcast_can_id, callibrate_command.data(), callibrate_command.size());

            // READ MSG
            CANFrame receivedMSG = can.readMSG();

            uint16_t expected_response_can_id = generateCanID(1, MASTER_CAN_ID);
            char expected_response_data[8] = {0};  // expected response is command_id, identifer_id, 0xff (True)
            expected_response_data[0] = (command_id << 4) | identifier_id;
            expected_response_data[1] = (0xff);

            if (receivedMSG.can_id != expected_response_can_id) {  // should receive correct source and destination
                state = false;
            }
            
            if (receivedMSG.data != expected_response_data) {
                state = false;
            }

            return state;
        }

        ReceivedState SetMotorPosition(int motor_id, float position) {
            // WRITE MSG
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x2;
            uint8_t identifier_id = 0x1; //replace later

            std::array<char, 8> set_motor_position_command = buildCommand(command_id, identifier_id);
            addMotorId(set_motor_position_command, motor_id);
            addFloat(set_motor_position_command, position);
            can.writeMSG(broadcast_can_id, set_motor_position_command.data(), set_motor_position_command.size());
            // READ MSG
            CANFrame receivedMSG = can.readMSG();
            
            uint16_t expected_response_can_id = generateCanID(1, MASTER_CAN_ID);
            char expected_response_data[8] = {0};

            expected_response_data[0] = (command_id << 4) | identifier_id;
            expected_response_data[1] = motor_id << 4;

            ReceivedState received_state = convertReceivedState(receivedMSG);
            return received_state;
        }

        ReceivedState SetMotorSpeed(int motor_id, float speed) {
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x3;
            uint8_t identifier_id = 0x1; 
            
            std::array<char, 8> set_motor_speed_command = buildCommand(command_id, identifier_id);
            addMotorId(set_motor_speed_command, motor_id);
            addFloat(set_motor_speed_command, speed);
            can.writeMSG(broadcast_can_id, set_motor_speed_command.data(), set_motor_speed_command.size());

            CANFrame receivedMSG = can.readMSG();
            
            uint16_t expected_response_can_id = generateCanID(1, MASTER_CAN_ID);
            char expected_response_data[8] = {0};

            expected_response_data[0] = (command_id << 4) | identifier_id;
            expected_response_data[1] = motor_id << 4;

            ReceivedState received_state = convertReceivedState(receivedMSG);
            return received_state;
        }

        std::pair<ReceivedState, bool> ToggleState(int motor_id, bool toggle_state) {
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x4;
            uint8_t identifier_id = 0x1;  // replace later

            std::array<char, 8> toggle_state_command = buildCommand(command_id, identifier_id);
            addMotorId(toggle_state_command, motor_id);
            addState(toggle_state_command, toggle_state);
            can.writeMSG(broadcast_can_id, toggle_state_command.data(), toggle_state_command.size());

            CANFrame receivedMSG = can.readMSG();

            uint16_t expected_response_can_id = generateCanID(1, MASTER_CAN_ID);
            
            ReceivedState received_state = convertReceivedState(receivedMSG);
            bool received_toggle_state = (receivedMSG.data[1] >> 1) & 0x01;
            
            return {received_state, received_toggle_state};
        }

        std::pair<ReceivedState, float> GetMotorPosition(int motor_id) {
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x5;
            uint8_t identifier_id = 0x1;  // replace later
            
            std::array<char, 8> get_motor_position = buildCommand(command_id, identifier_id);
            addMotorId(get_motor_position, motor_id);
            can.writeMSG(broadcast_can_id, get_motor_position.data(), get_motor_position.size());

            CANFrame receivedMSG = can.readMSG();

            ReceivedState received_state = convertReceivedState(receivedMSG);;
            float received_position;
            memcpy(&received_position, &receivedMSG.data[2], sizeof(float));

            return {received_state, received_position};
        }

        std::pair<ReceivedState, float> GetMotorSpeed(int motor_id) {
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            uint8_t command_id = 0x6;
            uint8_t identifier_id = 0x1;  // replace later
            
            std::array<char, 8> get_motor_speed = buildCommand(command_id, identifier_id);
            addMotorId(get_motor_speed, motor_id);
            can.writeMSG(broadcast_can_id, get_motor_speed.data(), get_motor_speed.size());

            CANFrame receivedMSG = can.readMSG();

            ReceivedState received_state = convertReceivedState(receivedMSG);;
            float received_position;
            memcpy(&received_position, &receivedMSG.data[2], sizeof(float));

            return {received_state, received_position};
        }

        std::pair<Datapoint, float> BroadcastDataPoint() {
            CANFrame receivedMSG = can.readMSG();

            Datapoint datapoint;
            datapoint.stream_id = (receivedMSG.data[0] & 0x0f) << 4;
            datapoint.channel_id = receivedMSG.data[1] & ~0x0f;
            float received_data;
            memcpy(&received_data, &receivedMSG.data[2], sizeof(float));

            return {datapoint, received_data};
        }

        std::pair<Datapoint, float> RequestDataPoint(int stream_id, int channel_id) {
            uint16_t broadcast_can_id = generateCanID(MASTER_CAN_ID, 1);
            char data[8] = {0};

            uint8_t command_id = 0x8;
            uint8_t stream_id = stream_id;
            
            data[0] = (command_id << 4) | stream_id;
            data[1] = (channel_id & 0x0f) << 4;

            can.writeMSG(broadcast_can_id, data, sizeof(data));

            CANFrame receivedMSG = can.readMSG();

            Datapoint datapoint;
            datapoint.stream_id = (receivedMSG.data[0] & 0x0f) << 4;
            datapoint.channel_id = receivedMSG.data[1] & ~0x0f;
            float received_data;
            memcpy(&received_data, &receivedMSG.data[2], sizeof(float));

            return {datapoint, received_data};
        }

    private:
        WrappedCANBus& can;
        std::array<char, 8> buildCommand(uint8_t command_id, uint8_t identifier_id) {
            std::array<char, 8> payload = {0};

            payload[0] = (command_id << 4) | identifier_id;
            return payload;
        }

        void addMotorId(std::array<char, 8>& payload, int motor_id) {
            payload[1] = (motor_id & 0x0f) << CommandByteLayout::MOTOR_ID_POS;
        }
        
        void addFloat(std::array<char, 8>& payload, float floatValue) {
            uint32_t temp;
            memcpy(&temp, &floatValue, sizeof(uint32_t));

            payload[2] = (temp >> 24) & 0xFF;
            payload[3] = (temp >> 16) & 0xFF;
            payload[4] = (temp >> 8) & 0xFF;
            payload[5] = temp & 0xFF;
        }

        void addState(std::array<char, 8>& payload, bool toggle_state) {
            const uint8_t enable_mask = 0x01 << CommandByteLayout::STATE_BIT_POS;
            if (toggle_state) {
                payload[1] = payload[1] | enable_mask;
            }
            else {
                payload[1] = payload[1] & ~(enable_mask);
            }
        }

        ReceivedState convertReceivedState(CANFrame &receivedMSG) {
            ReceivedState received_state;
            received_state.motor_id = receivedMSG.data[1] & ~0x0f;
            received_state.error_flag = (receivedMSG.data[1] >> 3) & 0x01;
            received_state.uncallibrated_flag = (receivedMSG.data[1] >> 2) & 0x01;
            return received_state;
        }
};