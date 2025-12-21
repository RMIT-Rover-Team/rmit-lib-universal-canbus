#include "RoverCanSlave.h"
#include "CanbusController/GenericCan.h"
#include "CommandPacker/CommandUtils.h"
#include <iostream>
#include <cstring>

RoverCanSlave::RoverCanSlave(uint8_t slave_id, GenericCan* can_bus) : can(can_bus) {
    std::cout << "CAN Slave initialized with ID: " << static_cast<int>(m_slave_id) << std::endl;

    //Set up everything
    this->m_slave_id = slave_id;
    this->can = can_bus;

}

void RoverCanSlave::listen() {
    std::cout << "Slave is listening for messages..." << std::endl;

    //Command Buffer
    Command myCommand;
    Command returnCommand;

    while (true) {
        //Await a message to me from any device
        //Upper 6 bits are the destination, lower 6 bits are the source
        //This means that the netmask should be 0xfc0 (0b111111000000)
        CANFrame receivedMSG = can->readMSGFrom(this->m_slave_id << 6, 0xfc0);

        //Extract the command and identifier
        uint8_t command_id, identifier_id;
        
        //Decode the parameters
        myCommand.clearCommand();
        memcpy(myCommand.getBuffer(), receivedMSG.data, receivedMSG.can_dlc);

        this->unpack4(myCommand.getNextUint8(), &command_id, &identifier_id);

        //Get the dest and source so we can reply
        uint8_t destination_id, source_id;
        RoverCanSlave::parseCanID(receivedMSG.can_id, &destination_id, &source_id);


        //Debug dump the data
        std::cout << "Received from " << source_id << " to " << destination_id << " command " << command_id << " identifier " << identifier_id << std::endl;


        //Decode the message
        uint8_t MotorOrChannelID, Flags;
        RoverCanSlave::unpack4(myCommand.getNextUint8(), &MotorOrChannelID, &Flags);

        //Extract the floating value
        float received_data = myCommand.getNextFloat();

        //Start building the return command
        returnCommand.clearCommand();
        //Add the command ID
        returnCommand.addUInt8( RoverCanSlave::pack4(command_id, identifier_id) );

        //Add motor ID and flags
        returnCommand.addUInt8( RoverCanSlave::pack4(MotorOrChannelID, Flags) );

        float floatResult = 0;

        //Switch on the command
        switch (command_id) {
            case CMD_ESTOP:
                std::cout << "E-Stop requested" << std::endl;
                (*handleEStop)();
                break;
            case CMD_CALIBRATE_RESET:
                std::cout << "Calibrate/reset requested" << std::endl;
                (*handleCalibrate)(MotorOrChannelID);
                break;
            case CMD_SET_MOTOR_POSITION:
                std::cout << "Set motor position requested" << std::endl;
                (*handleSetMotorPosition)(MotorOrChannelID, received_data);
                break;
            case CMD_SET_MOTOR_SPEED:
                std::cout << "Set motor speed requested" << std::endl;
                (*handleSetMotorSpeed)(MotorOrChannelID, received_data);
                break;
            case CMD_TOGGLE_STATE:
                std::cout << "Toggle state requested" << std::endl;
                (*handleToggleState)(MotorOrChannelID, Flags);
                break;
            case CMD_GET_MOTOR_POSITION:
                std::cout << "Get motor position requested" << std::endl;
                floatResult = (*handleGetMotorPosition)(MotorOrChannelID);
                break;
            case CMD_GET_MOTOR_SPEED:
                std::cout << "Get motor speed requested" << std::endl;
                floatResult = (*handleGetMotorPosition)(MotorOrChannelID);
                break;

            case CMD_REQUEST_DATAPOINT:
                std::cout << "Request data point requested" << std::endl;
                floatResult = (*handleRequestDataPoint)(identifier_id, MotorOrChannelID);
                break;

            default:
                std::cerr << "Warning: received unknown command, 0x" << std::hex << (int)command_id << std::endl;
                break;
        }

        //Pack the return value
        returnCommand.addFloat(floatResult);

        //Send the return message
        std::cout << "Replying to " << source_id << " from " << destination_id << std::endl;
        can->writeMSG(RoverCanSlave::generateCanID(source_id, destination_id), (char*)returnCommand.getBuffer(), returnCommand.getBufferLength());


    }
}

void RoverCanSlave::broadcastDP(int streamID, int channelID, double value){
    Command myCommand;

    const uint8_t command_id = 0x7;

    uint16_t broadcast_can_id = RoverCanSlave::generateCanID(m_slave_id, 0xFF); // Broadcast to all

    //Add Command and Stream
    myCommand.addUInt8( ((command_id & 0x4) << 4) | (streamID & 0x4) );

    // Add channel ID
    myCommand.addUInt8( ((channelID & 0x4) << 4) | (0 & 0x4) );

    //Add data point
    myCommand.addFloat(value);

    can->writeMSG(broadcast_can_id, (char*)myCommand.getBuffer(), myCommand.getBufferLength());
}


uint16_t RoverCanSlave::generateCanID(uint8_t source, uint8_t dest) {
    uint16_t canID = 0;
    canID |= (dest & 0x3f) << 6;
    canID |= (source & 0x3f);
    return canID;
}

// Helper functions
void RoverCanSlave::parseCanID(uint16_t can_id, uint8_t* dest_id, uint8_t* source_id) {
    *dest_id = (can_id >> 6) & 0x3f;
    *source_id = can_id & 0x3f;
}

inline uint8_t RoverCanSlave::pack4(uint8_t A, uint8_t B) {
    A &= 0x04;
    B &= 0x04;
    
    return ((uint8_t)(A << 4) | B);
}

inline void RoverCanSlave::unpack4(uint8_t IN, uint8_t *A, uint8_t *B) {
    //Jonathan being smart and actually checking the pointers
    if (A) *A = (IN >> 4) & 0x04;
    if (B) *B = IN & 0x04;
}

//Default handlers
void RoverCanSlave::handleSimpleCall() {
    std::cout << "Simple call" << std::endl;
}

void RoverCanSlave::handleDirectCall(int target) {
    std::cout << "Direct call to " << target << std::endl;
}

void RoverCanSlave::handleSetFloatType(int target, double in) {
    std::cout << "Set float type of " << target << " to " << in << std::endl;
}

double RoverCanSlave::handleGetFloatType(int target) {
    std::cout << "Get float type of " << target << std::endl;
    return 0.123;
}

void RoverCanSlave::handleSetter(int target, uint8_t setV) {
    std::cout << "Setter of " << target << " to " << setV << std::endl; 
}

double RoverCanSlave::handleRequest(int streamID, int channelID) {
    std::cout << "Request data point of " << streamID << " Channel " << channelID << std::endl;
    return 0.123;
}