#include "RoverCanSlave.h"
#include "CanbusController/GenericCan.h"
#include "CommandPacker/CommandUtils.h"
#include <iostream>
#include <map>
#include <cstring>


class RoverCanSlave {
    RoverCanSlave::RoverCanSlave(uint8_t slave_id, GenericCan& can_bus) : can(can_bus) {
        std::cout << "CAN Slave initialized with ID: " << static_cast<int>(m_slave_id) << std::endl;

        //Set up everything
        this->m_slave_id = slave_id;
        // this->can = can_bus;

        this->handleCommand[0x0] = &handleEStop;
        this->handleCommand[0x1] = &handleCalibrate;
        this->handleCommand[0x2] = &handleSetMotorPosition;
        this->handleCommand[0x3] = &handleSetMotorSpeed;
        this->handleCommand[0x4] = &handleToggleState;
        this->handleCommand[0x5] = &handleGetMotorPosition;
        this->handleCommand[0x6] = &handleGetMotorSpeed;
        this->handleCommand[0x8] = &handleRequestDataPoint;
    }

    void RoverCanSlave::listen() {
        std::cout << "Slave is listening for messages..." << std::endl;
        while (true) {
            CANFrame receivedMSG = can.readMSG();

            char receivedCommand = 0;
            receivedCommand = receivedMSG.data[0];
            receivedCommand = (receivedCommand & 0xF0) >> 4;

            if (receivedCommand > 0x8) {
                std::cerr << "Warning: received unknown command, 0x" << std::hex << (int)receivedCommand << std::endl;
            }

            uint8_t dest_id;
            uint8_t source_id;
            parseCanID(receivedMSG.can_id, dest_id, source_id);

            (*handleCommand[receivedCommand]) (this, receivedMSG, source_id);
        }
    }

    void RoverCanSlave::broadcastDP(int streamID, int channelID, double value){
        Command myCommand;

        const uint8_t command_id = 0x7;

        uint16_t broadcast_can_id = generateCanID(m_slave_id, 0xFF); // Broadcast to all

        //Add Command and Stream
        myCommand.addUInt8( ((command_id & 0x4) << 4) | (streamID & 0x4) );

        // Add channel ID
        myCommand.addUInt8( ((channelID & 0x4) << 4) | (0 & 0x4) );

        //Add data point
        myCommand.addFloat(value);

        can.writeMSG(broadcast_can_id, (char*)myCommand.getBuffer(), myCommand.getBufferLength());

    }


    private:    
        uint8_t m_slave_id;
        WrappedCANBus& can;
        std::map<int, MotorState> m_motors; // state for each motor_id.

        uint16_t generateCanID(uint8_t source, uint8_t dest) {
            uint16_t canID = 0;
            canID |= (dest & 0x3f) << 6;
            canID |= (source & 0x3f);
            return canID;
        }

        void parseCanID(uint16_t can_id, uint8_t& dest_id, uint8_t& source_id) {
            uint8_t dest_id = (can_id >> 6) & 0x3f;
            uint8_t source_id = can_id & 0x3f;
        }

        void (*handleCommand[9])(RoverCanSlave*, CANFrame&, uint8_t);
        
        static void handleEStop(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            for (auto& pair : instance->m_motors) {
                pair.second.is_enabled = false;
                pair.second.speed = 0.0f;
            }

            instance->sendSimpleAck(msg.data[0], master_id);
        }

        static void handleCalibrate(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            int motor_id = (msg.data[1] >> CommandByteLayout::MOTOR_ID_POS) & 0x0f;
            std::cout << "Calibrate command received for motor " << motor_id << std::endl;
            
            // Simulate calibration
            instance->m_motors[motor_id].is_calibrated = true;
            instance->m_motors[motor_id].has_error = false;
            instance->m_motors[motor_id].position = 0.0;
            
            // true
            instance->sendSimpleAck(msg.data[0], master_id);
        }

        static void handleSetMotorPosition(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            int motor_id = (msg.data[1] >> CommandByteLayout::MOTOR_ID_POS) & 0x0f;
            float position;
            memcpy(&position, &msg.data[2], sizeof(float));

            std::cout << "Set Motor Position for motor " << motor_id << " to " << position << std::endl;
            instance->m_motors[motor_id].position = position;

            instance->sendStateResponse(msg.data[0], master_id, motor_id);
        }
        
        static void handleSetMotorSpeed(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            int motor_id = (msg.data[1] >> CommandByteLayout::MOTOR_ID_POS) & 0x0f;
            float speed;
            memcpy(&speed, &msg.data[2], sizeof(float));

            std::cout << "Set Motor Speed for motor " << motor_id << " to " << speed << std::endl;
            instance->m_motors[motor_id].speed = speed;

            instance->sendStateResponse(msg.data[0], master_id, motor_id);
        }

        static void handleToggleState(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            int motor_id = (msg.data[1] >> CommandByteLayout::MOTOR_ID_POS) & 0x0f;
            bool state = (msg.data[1] >> CommandByteLayout::STATE_BIT_POS) & 0x01;

            std::cout << "Toggle State for motor " << motor_id << " to " << (state ? "ON" : "OFF") << std::endl;
            instance->m_motors[motor_id].is_enabled = state;

            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, master_id);
            char response_payload[8] = {0};

            response_payload[0] = msg.data[0];
            response_payload[1] = instance->buildStateByte(motor_id);

            // add toggle state
            if (instance->m_motors[motor_id].is_enabled) {
                response_payload[1] |= (0x01 << 1);
            }

            instance->can.writeMSG(response_can_id, response_payload.data(), response_payload.size());
        }

        static void handleGetMotorPosition(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            int motor_id = (msg.data[1] >> CommandByteLayout::MOTOR_ID_POS) & 0x0f;
            std::cout << "Get Motor Position requested for motor " << motor_id << std::endl;
            
            instance->sendStateAndFloatResponse(msg.data[0], master_id, motor_id, instance->m_motors[motor_id].position);
        }

        static void handleGetMotorSpeed(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            int motor_id = (msg.data[1] >> CommandByteLayout::MOTOR_ID_POS) & 0x0f;
            std::cout << "Get Motor Speed requested for motor " << motor_id << std::endl;

            instance->sendStateAndFloatResponse(msg.data[0], master_id, motor_id, instance->m_motors[motor_id].speed);
        }
        
        static void handleRequestDataPoint(RoverCanSlave* instance, CANFrame& msg, uint8_t master_id) {
            uint8_t stream_id = msg.data[0] & 0x0f;
            uint8_t channel_id = (msg.data[1] >> 4) & 0x0f;
            std::cout << "DataPoint requested for Stream " << (int)stream_id << ", Channel " << (int)channel_id << std::endl;

            // --- Placeholder for data retrieval logic ---
            // In a real application, you would look up the data based on stream/channel.
            float data_value = 123.45f; 
            // -----------------------------------------

            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, master_id);
            char response_payload[8] = {0};
            
            // Re-pack stream and channel ID into response
            response_payload[0] = msg.data[0]; // Includes original stream ID
            response_payload[1] = msg.data[1]; // Includes original channel ID

            // Copy float data into payload
            memcpy(&response_payload[2], &data_value, sizeof(float));
            
            instance->can.writeMSG(response_can_id, response_payload.data(), response_payload.size());
        }

        void sendSimpleAck(uint8_t command_identifier_byte, uint8_t master_id) {
            uint16_t response_can_id = generateCanID(m_slave_id, master_id);
            char response_payload[8] = {0};
            response_payload[0] = command_identifier_byte;
            response_payload[1] = 0xff;
            can.writeMSG(response_can_id, response_payload.data(), response_payload.size());
        }
        
        void sendStateResponse(uint8_t command_identifier_byte, uint8_t master_id, int motor_id) {
            uint16_t response_can_id = generateCanID(m_slave_id, master_id);
            char response_payload[8] = {0};
            response_payload[0] = command_identifier_byte;
            response_payload[1] = buildStateByte(motor_id);
            can.writeMSG(response_can_id, response_payload.data(), response_payload.size());
        }

        // Sends a response containing motor state and a float value.
        void sendStateAndFloatResponse(uint8_t command_identifier_byte, uint8_t master_id, int motor_id, float value) {
            uint16_t response_can_id = generateCanID(m_slave_id, master_id);
            char response_payload[8] = {0};
            response_payload[0] = command_identifier_byte;
            response_payload[1] = buildStateByte(motor_id);
            
            // Copy float value into the payload
            memcpy(&response_payload[2], &value, sizeof(float));

            can.writeMSG(response_can_id, response_payload.data(), response_payload.size());
        }

        // Helper to construct the state byte for a given motor.
        char buildStateByte(int motor_id) {
            char state_byte = 0;
            const auto& motor = m_motors[motor_id];

            // Add motor_id
            state_byte |= (motor_id & 0x0f) << CommandByteLayout::MOTOR_ID_POS;

            // Add flags
            if (motor.has_error) {
                state_byte |= 1 << CommandByteLayout::ERROR_FLAG_POS;
            }
            if (!motor.is_calibrated) {
                state_byte |= 1 << CommandByteLayout::UNCALIBRATED_FLAG_POS;
            }

            return state_byte;
        }

        
};