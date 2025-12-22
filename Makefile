testMaster:
	@g++ -o TestLinuxMaster TestLinuxMaster.cpp RoverCanMaster.cpp CanbusController/SocketCanWrapper.cpp CommandPacker/CommandUtils.cpp CommandPacker/Hermes.cpp -I. -I./CanbusController -I./CommandPacker

testSlave:
	@g++ -o TestLinuxSlave TestLinuxSlave.cpp RoverCanSlave.cpp CanbusController/SocketCanWrapper.cpp CommandPacker/CommandUtils.cpp CommandPacker/Hermes.cpp -I. -I./CanbusController -I./CommandPacker

all: testMaster testSlave

clean:
	@rm -f TestLinuxMaster TestLinuxSlave