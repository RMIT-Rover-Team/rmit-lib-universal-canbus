// to do
// change naming of some variables
// make test cases
// fill out all identifier ids
// add validation?
// fix reads to actually work properly instead of just reading every output.

#include "RoverCanMaster.h"
#include "GenericCan.h"
#include "CommandUtils.h"
#include "CanTypes.h"

// ping
// estop
// txint8
// txint16
// txfloat
// txdata

RoverCanMaster::RoverCanMaster(GenericCan& my_can)
  : can(my_can){
}


uint16_t RoverCanMaster::generate_header(uint8_t group, uint8_t device, uint8_t command){
  uint16_t header = 0;
  
  header |= (group & 0x3) << 9;
  header |= (device & 0x1f) << 4;
  header |= (command & 0xf);
  
  return header;
}

void RoverCanMaster::ping(uint8_t group, uint8_t device) {
  printf("Ping\n");
  Command myCommand;

  // WRITE MSG
  uint16_t canbus_header = generate_header(group, device, CommandID::PING);
  can.writeMSG(canbus_header, 0, 0);
}

void RoverCanMaster::estop(uint8_t group, uint8_t device) {
  printf("Estop\n");
  Command myCommand;

  // WRITE MSG
  uint16_t canbus_header = generate_header(group, device, CommandID::ESTOP);
  can.writeMSG(canbus_header, 0, 0);
}   

void RoverCanMaster::tx_int8(uint8_t group, uint8_t device, int8_t numbers[8]) {
  printf("Tx_int8");
  Command myCommand;

  uint16_t canbus_header = generate_header(group, device, CommandID::TXINT8);

  for (int i = 0; i < 8; i++) {
    myCommand.addInt8(numbers[i]);
  }

  can.writeMSG(canbus_header, (char*)myCommand.getBuffer(), myCommand.getBufferLength());
}

void RoverCanMaster::tx_int16(uint8_t group, uint8_t device, int16_t numbers[4]) {
  printf("Tx_int16");
  Command myCommand;

  uint16_t canbus_header = generate_header(group, device, CommandID::TXINT16);

  for (int i = 0; i < 4; i++) {
    myCommand.addInt16(numbers[i]);
  }

  can.writeMSG(canbus_header, (char*)myCommand.getBuffer(), myCommand.getBufferLength());
}

void RoverCanMaster::tx_float(uint8_t group, uint8_t device, float numbers[2]) {
  printf("Tx_float");
  Command myCommand;

  uint16_t canbus_header = generate_header(group, device, CommandID::TXFLOAT);

  for (int i = 0; i < 2; i++) {
    myCommand.addFloat(numbers[i]);
  }

  can.writeMSG(canbus_header, (char*)myCommand.getBuffer(), myCommand.getBufferLength());
}

void RoverCanMaster::tx_data(uint8_t group, uint8_t device, uint8_t data[8]) {
  printf("Tx_data");
  Command myCommand;
  
  uint16_t canbus_header = generate_header(group, device, CommandID::TXDATA);

  for (int i = 0; i < 8; i++) {
    myCommand.addUInt8(data[i]);
  }

  can.writeMSG(canbus_header, (char*)myCommand.getBuffer(), myCommand.getBufferLength());
}

void RoverCanMaster::tx_data2(uint8_t group, uint8_t device, uint8_t data[8]) {
  printf("Tx_data");
  Command myCommand;
  
  uint16_t canbus_header = generate_header(group, device, CommandID::TXDATA);

  for (int i = 0; i < 8; i++) {
    myCommand.addUInt8(data[i]);
  }

  can.writeMSG(canbus_header, (char*)myCommand.getBuffer(), myCommand.getBufferLength());
}

std::vector<CANFrame> RoverCanMaster::frame_history() const {
  std::lock_guard<std::mutex> lock(frame_history_mtx_);
  return {frame_history_.begin(), frame_history_.end()};
}

void RoverCanMaster::listen_thread() {
  std::cout << "Listen thread started!" << std::endl;
  while (listening) {
    if (can.available()){
      CANFrame message = can.readMSG();

      {
        std::lock_guard<std::mutex> lock(frame_history_mtx_);
        frame_history_.push_back(message);

        if (frame_history_.size() > 1000) {
          frame_history_.pop_front();
        }
        if (on_frame_received) {
          on_frame_received();
        }
      }
      int group_id  = (message.can_id &
                        HeaderMask::GROUP_MASK) >>
                        HeaderLayout::DEVICE_ID_SIZE + HeaderLayout::CMD_ID_SIZE;
      int device_id = (message.can_id &
                        HeaderMask::DEVICE_MASK) >>
                        HeaderLayout::CMD_ID_SIZE;
      int cmd_id    = (message.can_id & 
                        HeaderMask::CMD_MASK);
    
      switch(cmd_id) {
        case CommandID::PING: {
          (*handle_ping)(group_id, device_id);
          break;
        }
        case CommandID::BRINT8: {
          int8_t data[8];
          for (int i = 0; i < 8; i++) {
            data[i] = message.data[i];
          }
          (*handle_br_int8)(group_id, device_id, data);
          break;
        }
        case CommandID::BRINT16: {
          int16_t data[4];
          for (int i = 0; i < 4; i++) {
            uint32_t byte_1 = static_cast<uint8_t>(message.data[i * 2]);
            uint32_t byte_0 = static_cast<uint8_t>(message.data[i * 2 + 1]);

            uint32_t raw_bytes =  (byte_1) << 8 |
                                  byte_0;
            
            std::memcpy(&data[i], &raw_bytes, sizeof(int16_t));
          }
          (*handle_br_int16)(group_id, device_id, data);
          break;
        }
        case CommandID::BRFLOAT: {
          float data[2];
          for (int i = 0; i < 2; i++) {
            uint32_t byte_3 = static_cast<uint8_t>(message.data[i * 4]);
            uint32_t byte_2 = static_cast<uint8_t>(message.data[i * 4 + 1]);
            uint32_t byte_1 = static_cast<uint8_t>(message.data[i * 4 + 2]);
            uint32_t byte_0 = static_cast<uint8_t>(message.data[i * 4 + 3]);

            uint32_t raw_bytes =  (byte_3 << 24)  | 
                                  (byte_2 << 16)  |
                                  (byte_1 << 8)   | 
                                  byte_0;

            std::memcpy(&data[i], &raw_bytes, sizeof(float));
          }
          (*handle_br_float)(group_id, device_id, data);
          break;
        }
        case CommandID::BRDATA: {
          break;
        }
        case CommandID::BRDATA2: {
          break;
        }
      }
    }
  }
}

void RoverCanMaster::start_listen_thread() {
  if (listening) return;
  listening = true;
  listen_worker = std::thread(&RoverCanMaster::listen_thread, this);
}

void RoverCanMaster::stop_listen_thread() {
  if (listening) {
    listening = false;
    if (listen_worker.joinable()) {
      listen_worker.join();
    }
  }
}