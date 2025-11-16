#include "RoverCanSlave.h"
#include "CanbusController/GenericCan.h"
#include "CommandPacker/CommandUtils.h"
#include <iostream>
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

            uint8_t command_id, identifier_id;
            unpackId(receivedMSG.data[0], &command_id, &identifier_id);

            if (command_id >= num_commands) {
                std::cerr << "Warning: received unknown command, 0x" << std::hex << (int)command_id << std::endl;
            }

            uint8_t destination_id, source_id;
            parseCanId(receivedMSG.can_id, destination_id, source_id);

            (*handleCommand[command_id]) (this, receivedMSG, source_id);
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
        GenericCan& can;
        MotorState m_motors[num_motors]; // state for each motor_id.

        uint16_t generateCanID(uint8_t source, uint8_t dest) {
            uint16_t canID = 0;
            canID |= (dest & 0x3f) << 6;
            canID |= (source & 0x3f);
            return canID;
        }
        
        // Command functions
        void (*handleCommand[num_commands])(RoverCanSlave*, CANFrame&, uint8_t);
    
        static void handleEStop(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            for (int i = 0; i < num_motors; i++) {
                instance->m_motors[i].is_enabled = false;
                instance->m_motors[i].speed = 0.0f;
            }
            
            Command eStopCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildAckCommand(eStopCommand, msg.data[0]);
            instance->can.writeMSG(response_can_id, (char*)eStopCommand.getBuffer(), eStopCommand.getBufferLength());
        }

        static void handleCalibrate(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            int motor_id = (msg.data[1] >> CANResponseFrame::MOTOR_ID_POS) & 0x0f;
            std::cout << "Calibrate command received for motor " << motor_id << std::endl;
            
            // Simulate calibration
            instance->m_motors[motor_id].is_calibrated = true;
            instance->m_motors[motor_id].has_error = false;
            instance->m_motors[motor_id].position = 0.0;
            
            Command callibrateCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildAckCommand(callibrateCommand, msg.data[0]);
            instance->can.writeMSG(response_can_id, (char*)callibrateCommand.getBuffer(), callibrateCommand.getBufferLength());
        }

        static void handleSetMotorPosition(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            uint8_t motor_id = (msg.data[1] >> CANResponseFrame::MOTOR_ID_POS) & 0x0f;
            float position;
            memcpy(&position, &msg.data[2], sizeof(float));

            std::cout << "Set Motor Position for motor " << motor_id << " to " << position << std::endl;
            instance->m_motors[motor_id].position = position;

            Command setMotorPositionCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildMotorStateCommand(setMotorPositionCommand, msg.data[0], motor_id);
            instance->can.writeMSG(response_can_id, (char*)setMotorPositionCommand.getBuffer(), setMotorPositionCommand.getBufferLength());
        }
        
        static void handleSetMotorSpeed(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            int motor_id = (msg.data[1] >> CANResponseFrame::MOTOR_ID_POS) & 0x0f;
            float speed;
            memcpy(&speed, &msg.data[2], sizeof(float));

            std::cout << "Set Motor Speed for motor " << motor_id << " to " << speed << std::endl;
            instance->m_motors[motor_id].speed = speed;

            Command setMotorSpeedCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildMotorStateCommand(setMotorSpeedCommand, msg.data[0], motor_id);
            instance->can.writeMSG(response_can_id, (char*)setMotorSpeedCommand.getBuffer(), setMotorSpeedCommand.getBufferLength());
        }

        static void handleToggleState(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            int motor_id = (msg.data[1] >> CANResponseFrame::MOTOR_ID_POS) & 0x0f;
            bool state = (msg.data[1] >> CANResponseFrame::STATE_BIT_POS) & 0x01;

            std::cout << "Toggle State for motor " << motor_id << " to " << (state ? "ON" : "OFF") << std::endl;
            instance->m_motors[motor_id].is_enabled = state;


            Command setToggleStateCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildMotorStateCommand(setToggleStateCommand, msg.data[0], motor_id, instance->m_motors[motor_id].is_enabled);
            instance->can.writeMSG(response_can_id, (char*)setToggleStateCommand.getBuffer(), setToggleStateCommand.getBufferLength());
        }

        static void handleGetMotorPosition(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            int motor_id = (msg.data[1] >> CANResponseFrame::MOTOR_ID_POS) & 0x0f;
            std::cout << "Get Motor Position requested for motor " << motor_id << std::endl;
            
            Command getMotorPositionCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildMotorStateCommand(getMotorPositionCommand, msg.data[0], motor_id, instance->m_motors[motor_id].position);
            instance->can.writeMSG(response_can_id, (char*)getMotorPositionCommand.getBuffer(), getMotorPositionCommand.getBufferLength());
        }

        static void handleGetMotorSpeed(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            int motor_id = (msg.data[1] >> CANResponseFrame::MOTOR_ID_POS) & 0x0f;
            std::cout << "Get Motor Speed requested for motor " << motor_id << std::endl;

            Command getMotorSpeedCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);

            instance->buildMotorStateCommand(getMotorSpeedCommand, msg.data[0], motor_id, instance->m_motors[motor_id].speed);
            instance->can.writeMSG(response_can_id, (char*)getMotorSpeedCommand.getBuffer(), getMotorSpeedCommand.getBufferLength());
        }
        
        static void handleRequestDataPoint(RoverCanSlave* instance, CANFrame& msg, uint8_t source_id) {
            uint8_t stream_id, channel_id;
            instance->unpackId(msg.data[0], &stream_id, &channel_id);
            std::cout << "DataPoint requested for Stream " << (int)stream_id << ", Channel " << (int)channel_id << std::endl;

            uint8_t channel_id = msg.data[1] & 0x0F;

            // placeholder value
            float data = 123.45;

            // get datapoint command
            Command requestDataPointCommand;
            uint16_t response_can_id = instance->generateCanID(instance->m_slave_id, source_id);
            
            instance->buildRequestDatapointCommand(requestDataPointCommand, msg.data[0], channel_id, data);
            instance->can.writeMSG(response_can_id, (char*)requestDataPointCommand.getBuffer(), requestDataPointCommand.getBufferLength());
        }

        // Command payload builder functions
        void buildAckCommand(Command &command, uint8_t identifier_byte) {
            command.addUInt8(identifier_byte);
            command.addUInt8(0xff);
        }
        
        void buildMotorStateCommand(Command &command, uint8_t identifier_byte, uint8_t motor_id) {
            command.addUInt8(identifier_byte);
            command.addUInt8(buildMotorStateByte(motor_id));
        }

        void buildMotorStateCommand(Command &command, uint8_t identifier_byte, uint8_t motor_id, bool toggle_state) {
            command.addUInt8(identifier_byte);
            command.addUInt8(buildMotorStateByte(motor_id, toggle_state));
        }
        
        void buildMotorStateCommand(Command &command, uint8_t identifier_byte, uint8_t motor_id, float received_data) {
            command.addUInt8(identifier_byte);
            command.addUInt8(buildMotorStateByte(motor_id));
            command.addUInt16(received_data);
        }

        void buildRequestDatapointCommand(Command &command, uint8_t identifier_byte, uint8_t channel_id, float received_data) {
            command.addUInt8(identifier_byte);
            command.addUInt8((channel_id << 4) & 0xF0);
            command.addUInt8(received_data);
            
        }

        // Helper to construct the state byte for a given motor.
        char buildMotorStateByte(uint8_t motor_id) {
            char state_byte = 0;
            const auto& motor = m_motors[motor_id];

            // Add motor_id
            state_byte |= (motor_id & 0x0f) << CANResponseFrame::MOTOR_ID_POS;

            // Add flags
            if (motor.has_error) {
                state_byte |= 1 << CANResponseFrame::ERROR_FLAG_POS;
            }
            if (!motor.is_calibrated) {
                state_byte |= 1 << CANResponseFrame::UNCALIBRATED_FLAG_POS;
            }

            return state_byte;
        }

        char buildMotorStateByte(uint8_t motor_id, bool toggle_state) {
            char state_byte = buildMotorStateByte(motor_id);

            if (toggle_state) {
                state_byte |= (0x01 << 1);
            }

            return state_byte;
        }

        // Helper functions
        inline void parseCanId(uint16_t can_id, uint8_t& dest_id, uint8_t& source_id) {
            uint8_t dest_id = (can_id >> 6) & 0x3f;
            uint8_t source_id = can_id & 0x3f;
        }

        inline uint8_t packId(uint8_t command_id, uint8_t identifier_id) {
            command_id &= CANResponseFrame::CMD_MASK;
            identifier_id &= CANResponseFrame::ID_MASK;
            
            return ((uint8_t)(command_id << 4) | (identifier_id));
        }

        inline void unpackId(uint8_t byte, uint8_t *command_id, uint8_t *identifier_id) {
            if (command_id) *command_id = (byte >> 4) & CANResponseFrame::CMD_MASK;
            if (identifier_id) *identifier_id = byte & CANResponseFrame::CMD_MASK;
        }
};