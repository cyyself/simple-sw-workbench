#include "uart.h"
#include "trap.h"
#include "mmu.h"

#define TEST_PA      0x88100000UL
#define TEST_VA      0xC0000000UL
#define TEST_PATTERN0 0xDEADBEEFCAFEBABEUL
#define TEST_PATTERN1 0x1234567890ABCDEFUL
#define TEST_PATTERN2 0xAAAABBBBCCCCDDDDUL
#define TEST_PATTERN3 0x0123456789ABCDEFUL

int main(long hartid) {
    if (hartid != 0) while(1);

    setup_mtvec();

    print_s("=== Svpbmt IO mode test ===\r\n");

    // Step 1: Write test data to physical memory (no MMU yet, M-mode direct access)
    print_s("Step 1: Writing test data to PA ");
    dump_hex(TEST_PA);
    volatile unsigned long *phy_ptr = (volatile unsigned long *)TEST_PA;
    phy_ptr[0] = TEST_PATTERN0;
    phy_ptr[1] = TEST_PATTERN1;
    phy_ptr[2] = TEST_PATTERN2;
    phy_ptr[3] = TEST_PATTERN3;
    asm volatile("fence rw,rw");

    // Step 2: Enable MMU with identity mapping + menvcfg.PBMTE
    print_s("Step 2: Initializing MMU with Svpbmt enabled...\r\n");
    mmu_init();

    // Step 3: Add PBMT=IO mapping: VA 0xC0000000 -> PA 0x88100000 (4KB page)
    print_s("Step 3: Mapping VA ");
    dump_hex(TEST_VA);
    print_s("  -> PA ");
    dump_hex(TEST_PA);
    print_s("  with PBMT=IO\r\n");
    mmu_map_new_flags(simplemm.page_table_ptr, TEST_VA, TEST_PA, 0, SV39_PBMT_IO);

    // Step 4: Read through normal identity mapping (PMA/cacheable)
    print_s("Step 4: Reading via normal (PMA) mapping at VA ");
    dump_hex(TEST_PA);
    volatile unsigned long *pma_ptr = (volatile unsigned long *)TEST_PA;
    unsigned long pma_vals[4];
    for (int i = 0; i < 4; i++) pma_vals[i] = pma_ptr[i];

    // Step 5: Read through PBMT=IO mapping (non-cacheable, strongly-ordered)
    print_s("Step 5: Reading via PBMT=IO mapping at VA ");
    dump_hex(TEST_VA);
    volatile unsigned long *io_ptr = (volatile unsigned long *)TEST_VA;
    unsigned long io_vals[4];
    for (int i = 0; i < 4; i++) io_vals[i] = io_ptr[i];

    // Step 6: Compare results
    print_s("\r\nResults:\r\n");
    unsigned long expected[4] = {TEST_PATTERN0, TEST_PATTERN1, TEST_PATTERN2, TEST_PATTERN3};
    int pass = 1;
    for (int i = 0; i < 4; i++) {
        print_s("  data[");
        print_long(i);
        print_s("]  expected=");
        dump_hex(expected[i]);
        print_s("         PMA=");
        dump_hex(pma_vals[i]);
        print_s("          IO=");
        dump_hex(io_vals[i]);
        if (pma_vals[i] == expected[i] && io_vals[i] == expected[i]) {
            print_s("         -> PASS\r\n");
        } else {
            print_s("         -> FAIL\r\n");
            pass = 0;
        }
    }

    print_s("\r\n=== Svpbmt IO test ");
    if (pass) print_s("PASSED");
    else print_s("FAILED");
    print_s(" ===\r\n");

    return 0;
}
