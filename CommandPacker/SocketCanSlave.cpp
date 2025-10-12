#include "../CanbusController/SocketCanWrapper.h";

uint16_t generateCanID(uint8_t source, uint8_t dest){
    uint16_t canID = 0;
    canID |= (dest & 0x3f) << 6;
    canID |= (source & 0x3f);
    return canID;
}