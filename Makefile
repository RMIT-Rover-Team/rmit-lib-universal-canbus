testMaster:
	@g++ -o TestLinuxMaster TestLinuxMaster.cpp RoverCanMaster.cpp CanbusController/SocketCanWrapper.cpp CommandPacker/CommandUtils.cpp CommandPacker/Hermes.cpp -I. -I./CanbusController -I./Command

all: testMaster

clean:
	@rm -f TestLinuxMaster