CROSS_COMPILE :=	riscv64-linux-gnu-
CC		:=	$(CROSS_COMPILE)gcc
CXX		:=	$(CROSS_COMPILE)g++
OBJCOPY	:=	$(CROSS_COMPILE)objcopy
OBJDUMP :=  $(CROSS_COMPILE)objdump
EXTRA_CFLAGS := 
CFLAGS := -nostdlib -static -mcmodel=medany -fno-builtin-printf -O3 $(EXTRA_CFLAGS) -Wno-main -fno-pic --no-pic -no-pie
OBJS := start.o uart.o trap.o mmu.o
.PHONY: clean

all: start.bin dump.S

start.bin: start.elf
	$(OBJCOPY) -O binary $< $@

start.elf: linker.ld main.o $(OBJS)
	$(CXX) $(CFLAGS) -T $^ -lgcc -o $@

main.o: main.cpp
	$(CXX) $(CFLAGS) -c $< -o $@

start.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@

uart.o: uart.c
	$(CC) $(CFLAGS) -c $< -o $@

trap.o: trap.c
	$(CC) $(CFLAGS) -c $< -o $@

mmu.o: mmu.c
	$(CC) $(CFLAGS) -c $< -o $@

dump.S: start.elf
	$(OBJDUMP) -D $< > $@

clean:
	rm -f start.bin start.elf *.o
