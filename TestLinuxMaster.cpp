#include <iostream>
#include "RoverCanMaster.h"
#include "CanbusController/SocketCanWrapper.h"

int main(){
    WrappedCANBus myCan("can0");

    RoverCanMaster myMaster(myCan, MASTER_CAN_ID);
}