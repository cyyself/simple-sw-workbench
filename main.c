#include "uart.h"
#include "trap.h"
#include "mmu.h"

volatile int hart_fin[2];

int main(long hartid) {
    setup_mtvec();
    mmu_init();
    enter_smode();
    int wait = 0;
    do {
        wait = 0;
        for (int i=0;i<hartid;i++) {
            if (hart_fin[i] == 0) {
                print_s("Waiting for hart ");
                print_long(i);
                print_s("\r\n");
                wait = 1;
                break;
            }
        }
    } while(wait);
    print_s("Hello World from hart ");
    print_long(hartid);
    print_s("\r\n");
    hart_fin[hartid] = 1;
    // test svnapot
    // we have mapped 0x01000000+64KB to 0x81008000
    // and denied physical access to (0x81000000+32KB-0x81000000+32KB+4) by PMA
    // test write to 0x01000000
    unsigned long *ptr = (unsigned long*)0x01000000;
    *ptr = 0x12345678;
    print_s("write ok!\r\n");
    // test read from 0x81000000
    unsigned long *ptr2 = (unsigned long*)0x81000000;
    unsigned long val = *ptr2;
    dump_hex(val);
    // scan all pages
    for (int i=0;i<16;i++) {
        unsigned long *ptr = (unsigned long*)(0x01000000ul + i*4096);
        unsigned long val = *ptr;
        dump_hex(val);
        print_s("\r\n");
    }
    print_s("scan read finished\r\n");
    print_s("The next test should trap!\r\n");
    // test write to 0x01000000 + 32KB
    unsigned long *ptr3 = (unsigned long*)0x01007ff9;
    *ptr3 = 0x87654321;
    print_s("\r\n");
    print_s("Test done!\r\n");
    return 0;
}
