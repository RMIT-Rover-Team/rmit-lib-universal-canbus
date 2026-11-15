#include <gtest/gtest.h>
#include <universalcan/SocketCAN.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <cstddef>
#include <cstring>
#include <cstdlib>

// sudo modprobe vcan
// sudo ip link add dev vcan0 type vcan
// sudo ip link set up vcan0

class SocketCanWrapperTest : public ::testing::Test {
protected:
  SocketCAN* canbus;
  int test_socket;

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
    canbus = new SocketCAN("vcan0");

    if ((test_socket = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
      perror("Open Socket");
      throw 1;
    }

    struct ifreq ifr;

    strcpy(ifr.ifr_name, "vcan0");
    if (ioctl(test_socket, SIOCGIFINDEX, &ifr) < 0) {
      perror("Set CAN Filters");
      throw 1;
    }

    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(test_socket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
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

  // HELPER FUNCTIONS
  /// @brief Generates an arbitration id for the CAN Bus packet. Follows the CAN Bus 3.0 Standard
  /// @param group The group of devices to send the CAN Bus message to
  /// @param device The device to send the CAN Bus message to
  /// @param command The command to send
  /// @return
  uint32_t generate_header(uint8_t group, uint8_t device, uint8_t command) {
    uint16_t header = 0;

    header |= (group & 0x3) << 9;
    header |= (device & 0x1f) << 4;
    header |= (command & 0xf);

    return header;
  }

  can_frame generate_frame(uint32_t id, const char* data, std::size_t length) {
    can_frame frame;
    const std::size_t payload_length =
      length > sizeof(frame.data) ? sizeof(frame.data) : length;

    frame.can_id = id;
    frame.can_dlc = static_cast<__u8>(payload_length);

    std::memset(frame.data, 0, sizeof(frame.data));
    std::memcpy(frame.data, data, payload_length);

    return frame;
  }
};

// SocketCAN(const char* interfaceName);
// SocketCAN(const char* interfaceName, uint32_t can_ids[8], uint32_t can_masks[8]);

// CANFrame readMSG() override;
// CANFrame readMSGFrom(uint32_t Id, uint32_t Mask) override;
// CANFrame readMSGFrom(uint32_t Id, uint32_t Mask, uint32_t timeout_ms) override;

// int writeMSG(uint32_t IdAndFlags, const char* data, uint8_t length) override;

// void clearBuffer() override;

// bool available() override;
// bool availableFrom(uint32_t Id, uint32_t Mask) override;

// void disableLoopback();

// void set_socket_filter(uint32_t can_ids[8], uint32_t can_masks[8]);

// --- Test Cases ---
TEST_F(SocketCanWrapperTest, WriteMSGOnce) {
  const int8_t test_numbers[8] = {1, -2, 3, -4, 5, -6, 7, -8};

  canbus->writeMSG(0, reinterpret_cast<const char*>(test_numbers), 8);

  struct can_frame frame;
  int nbytes = read(test_socket, &frame, sizeof(struct can_frame));

  for(int i = 0; i < 8; ++i) {
    EXPECT_EQ(static_cast<int8_t>(frame.data[i]), test_numbers[i]);
  }
}

TEST_F(SocketCanWrapperTest, ReadMSGOnce) {
  const int8_t test_numbers[8] = {1, -2, 3, -4, 5, -6, 7, -8};
  const int group = 2, device = 31, command = 5;
  const uint32_t id = generate_header(group, device, command);

  struct can_frame frame = generate_frame(
    id, reinterpret_cast<const char*>(test_numbers), sizeof(test_numbers));

  const ssize_t bytes_written = ::write(test_socket, &frame, sizeof(frame));

  ASSERT_EQ(
    bytes_written,
    static_cast<ssize_t>(sizeof(frame))
  ) << std::strerror(errno);

  CANFrame received_frame = canbus->readMSG();
  for(int i = 0; i < 8; ++i) {
    EXPECT_EQ(static_cast<int8_t>(received_frame.data[i]), test_numbers[i]);
  }
}

// READ MSG TESTS
TEST_F(SocketCanWrapperTest, ReadMSGFromOnce) {
  // var initialization
  const int8_t test_numbers[8] = {1, -2, 3, -4, 5, -6, 7, -8};
  const int group = 2, device = 31, command = 5;
  const uint32_t id = generate_header(group, device, command);

  struct can_frame frame = generate_frame(
    id, reinterpret_cast<const char*>(test_numbers), sizeof(test_numbers));
  write(test_socket, &frame, sizeof(can_frame));

  CANFrame received_frame = canbus->readMSGFrom(id, 0b11111110000);
  for(int i = 0; i < 8; ++i) {
    EXPECT_EQ(static_cast<int8_t>(received_frame.data[i]), test_numbers[i]);
  }
}

TEST_F(SocketCanWrapperTest, ReadMSGFromOnceWithGarbage) {
  const int8_t test_numbers[8] = {1, -2, 3, -4, 5, -6, 7, -8};
  const int group = 2, device = 31, command = 5;
  const uint32_t id = generate_header(group, device, command);

  struct can_frame frame = generate_frame(
    id, reinterpret_cast<const char*>(test_numbers), sizeof(test_numbers));

  write(test_socket, &frame, sizeof(can_frame));

  CANFrame received_frame = canbus->readMSGFrom(id, 0b11111110000);
  for(int i = 0; i < 8; ++i) {
    EXPECT_EQ(static_cast<int8_t>(received_frame.data[i]), test_numbers[i]);
  }
}
