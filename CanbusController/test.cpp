#include "SocketCanWrapper.h"
#include "gtest/gtest.h"
#include <iostream>
#include <unistd.h>
#include <iomanip>

void print_frame_data(const char* label, const unsigned char* data) {
    printf("%s: ", label);
    for (int i = 0; i < sizeof(CANFrame); ++i) {
        printf("%02X ", data[i]);
    }
    printf("\n");
}
class SocketCanTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        // Ensure vcan is setup
        system("sudo modprobe vcan");
        system("sudo ip link add dev vcan0 type vcan");
        system("sudo ip link set up vcan0");
        sleep(1);
    }

    static void TearDownTestSuite() {
        system("sudo ip link delete vcan0");
    }

    void SetUp() override {
        try {
            canBusWriter = std::make_unique<WrappedCANBus>("vcan0");
            canBusReader = std::make_unique<WrappedCANBus>("vcan0");

            canBusWriter->clearBuffer();
            canBusReader->clearBuffer();
        } catch (int e) {
            FAIL() << "Failed to create WrappedCANBus objects for vcan0. Exception: " << e;
        }
    }

    void TearDown() override {
        // unique_ptr will handle destruction
    }

    std::unique_ptr<WrappedCANBus> canBusWriter;
    std::unique_ptr<WrappedCANBus> canBusReader;
};

TEST_F(SocketCanTest, WriteAndReadSuccess) {
    const uint32_t testId = 0x123;
    const char* testData = "HELLOCAN";
    const uint8_t dataLength = 8;

    int writeResult = canBusWriter->writeMSG(testId, testData, dataLength);
    ASSERT_EQ(writeResult, 0) << "The write operation should return 0 on success.";
    usleep(10000); // wait for msg to send to then read

    CANFrame receivedFrame = canBusReader->readMSG();

    print_frame_data("receivedFrame", (const unsigned char *) receivedFrame.data);
    print_frame_data("testData", (const unsigned char *) testData);
    // EXPECT_EQ(receivedFrame.can_id, testId);
    // EXPECT_EQ(receivedFrame.can_dlc, dataLength);

    EXPECT_EQ(strncmp(reinterpret_cast<const char*>(receivedFrame.data), testData, dataLength), 0);
};

TEST_F(SocketCanTest, ClearBufferEmptiesTheSocket) {
    canBusWriter->writeMSG(0x111, "garbage", 4);
    
    usleep(10000);
    ASSERT_TRUE(canBusReader->available()) << "Buffer should have data before clearing.";
    canBusReader->clearBuffer();
    EXPECT_FALSE(canBusReader->available()) << "Buffer should be empty after clearing.";
};

TEST_F(SocketCanTest, ReadMsgFromShouldFilterCorrectly) {
    uint32_t targetId = 0x777;
    uint32_t otherId = 0x666;
    canBusWriter->writeMSG(otherId, "IGNORE", 6);
    canBusWriter->writeMSG(targetId, "TARGET", 6);
    usleep(20000);
    CANFrame receivedFrame = canBusReader->readMSGFrom(targetId, 0x7FF);

    EXPECT_EQ(receivedFrame.can_id, targetId);
}


TEST_F(SocketCanTest, AvailableFromBehavesCorrectly) {
    // Scenario 1: No messages available
    ASSERT_FALSE(canBusReader->availableFrom(0x111, 0x7FF)) << "Should be false when no messages are sent.";

    // Scenario 2: Message is on the socket and is the correct one
    canBusWriter->writeMSG(0x222, "DATA", 4);
    usleep(10000); // Wait for message to arrive
    EXPECT_TRUE(canBusReader->availableFrom(0x222, 0x7FF)) << "Should find the message on the socket.";
    // The message should now be in the user buffer. Let's read it to confirm.
    CANFrame frame = canBusReader->readMSG();
    EXPECT_EQ(frame.can_id, 0x222);

    // Scenario 3: A non-matching message is on the socket
    canBusWriter->writeMSG(0x333, "OTHER", 5);
    usleep(10000);
    EXPECT_FALSE(canBusReader->availableFrom(0x444, 0x7FF)) << "Should be false for a non-matching ID.";
    // But the 0x333 message should now be in the user buffer
    EXPECT_TRUE(canBusReader->availableFrom(0x333, 0x7FF)) << "Should now find the buffered message.";
    frame = canBusReader->readMSG();
    EXPECT_EQ(frame.can_id, 0x333);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
