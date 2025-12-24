testMaster:
	@g++ -o TestLinuxMaster TestLinuxMaster.cpp ../libuniversalcan/RoverCanMaster.cpp ../libuniversalcan/CanbusController/SocketCanWrapper.cpp ../libuniversalcan/CommandPacker/CommandUtils.cpp -I. -I../libuniversalcan/CanbusController -I../libuniversalcan/CommandPacker

testSlave:
	@g++ -o TestLinuxSlave TestLinuxSlave.cpp ../libuniversalcan/RoverCanSlave.cpp ../libuniversalcan/CanbusController/SocketCanWrapper.cpp ../libuniversalcan/CommandPacker/CommandUtils.cpp -I. -I../libuniversalcan/CanbusController -I../libuniversalcan/CommandPacker

all: testMaster testSlave

clean:
	@rm -f TestLinuxMaster TestLinuxSlave