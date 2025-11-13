#include <iostream>
#include "RoverCanSlave.h"
#include "CanbusController/SocketCanWrapper.h"

int main(){
    WrappedCANBus myCan("can0");

    RoverCanSlave mySlave(2, myCan);
}