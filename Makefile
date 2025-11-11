testMaster:
	@g++ -o TestLinuxMaster TestLinuxMaster.cpp RoverCanMaster.cpp CanbusController/SocketCanWrapper.cpp CanbusController/CanBusController.cpp Command/Command.cpp -I. -I./CanbusController -I./Command

all: testMaster

clean:
	@rm -f TestLinuxMaster