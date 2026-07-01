#include <gtest/gtest.h>
#include "SocketCanWrapper.h"
#include <linux/can.h>
#include <linux/can/raw.h>
#include <cstdlib>

// sudo modprobe vcan
// sudo ip link add dev vcan0 type vcan
// sudo ip link set up vcan0

class SocketCanWrapperTest : public ::testing::Test {
protected:
  WrappedCANBus* canbus;
  int receiver_socket;

  static void SetUpTestSuite() {
    system("sudo modprobe vcan");
    system("sudo ip link add dev vcan0 type vcan");
    system("sudo ip link set up vcan0");
  }
  
  static void TearDownTestSuite() {
    int ret = system("sudo ip link delete vcan0 2>/dev/null");
    (void)ret;
  }

  void SetUp() override {
    canbus = new WrappedCANBus("vcan0");

    
    if ((receiver_socket = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
      perror("Open Socket");
      throw 1;
    }

    struct ifreq ifr;

    strcpy(ifr.ifr_name, "vcan0");
    if (ioctl(receiver_socket, SIOCGIFINDEX, &ifr) < 0) {
      perror("Set CAN Filters");
      throw 1;
    }

    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    
    if (bind(receiver_socket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
      perror("Bind Socket");
      throw 1;
    }

    //Clear and assign the address
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
  }

  void TearDown() override {
    delete canbus;
  }
};

// WrappedCANBus(const char* interfaceName);
// WrappedCANBus(const char* interfaceName, canid_t can_ids[8], canid_t can_masks[8]);

// CANFrame readMSG() override;
// CANFrame readMSGFrom(uint32_t Id, uint32_t Mask) override;
// CANFrame readMSGFrom(uint32_t Id, uint32_t Mask, uint32_t timeout_ms) override;
// CANFrame readReturnMSGFrom(uint32_t Id, uint32_t Mask, uint32_t timeout_ms, uint32_t command_id) override;

// int writeMSG(uint32_t IdAndFlags, const char* data, uint8_t length) override;

// void clearBuffer() override;

// bool available() override;
// bool availableFrom(uint32_t Id, uint32_t Mask) override;

// void disableLoopback();

// void set_socket_filter(canid_t can_ids[8], canid_t can_masks[8]);

// --- Test Cases ---
TEST_F(SocketCanWrapperTest, WriteMSG) {
  int8_t test_numbers[8] = {1, -2, 3, -4, 5, -6, 7, -8};
  int nbytes;
  struct can_frame frame;
  
  canbus->writeMSG(0, reinterpret_cast<const char*>(test_numbers), 8);

  nbytes = read(receiver_socket, &frame, sizeof(struct can_frame));

  for(int i = 0; i < 8; ++i) {
    EXPECT_EQ(static_cast<int8_t>(frame.data[i]), test_numbers[i]);
  }
}