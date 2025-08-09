#include "SocketCanWrapper.h"
#include <stdint.h>

WrappedCANBus::WrappedCANBus(const char* interfaceName){
    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
		perror("Open Socket");
		throw 1;
	}

    //Copy interface name and tell the CANBus socket about it
    strcpy(ifr.ifr_name, interfaceName);
    ioctl(s, SIOCGIFINDEX, &ifr);

    //Clear and assign the address
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
	addr.can_ifindex = ifr.ifr_ifindex;

    //Bind the socket
    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("Bind Socket");
		throw 2;
	}

}

CANFrame WrappedCANBus::readMSG(){
    int length = read(s, &frame, sizeof(struct can_frame));
    return frame;
}

int WrappedCANBus::writeMSG(uint32_t IdAndFlags, const char* data, uint8_t length){
    frame.can_id = IdAndFlags;
    frame.can_dlc = (length > 8) ? 8: length; //We only support 8 byte packets

    memcpy(frame.data,data,length);

    return write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame);
}

WrappedCANBus::~WrappedCANBus(){
    close(s);
}