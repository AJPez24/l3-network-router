all: hexread hexdump sender1 sender2 receiver stack

hexdump: hexdump.o util.o
	gcc -Wall -pedantic -o $@ $^

hexread: hexread.o util.o
	gcc -Wall -pedantic -o $@ $^

receiver: receiver.o util.o cs431vde.o
	gcc -Wall -pedantic -o $@ $^

sender1: sender1.o util.o cs431vde.o
	gcc -Wall -pedantic -o $@ $^

sender2: sender2.o util.o cs431vde.o
	gcc -Wall -pedantic -o $@ $^

stack: stack.o ethernet.o ip.o arp.o icmp.o tcp.o util.o cs431vde.o crc32.o
	gcc -Wall -pedantic -o $@ $^

%.o: %.c
	gcc -Wall -pedantic -c -o $@ $^	

.PHONY: clean
clean:
	rm -f hexdump
	rm -f hexread
	rm -f receiver
	rm -f sender
	rm -f stack
	rm -f *.o
