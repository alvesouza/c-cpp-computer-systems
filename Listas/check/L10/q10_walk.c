/* L10 Q10 (worked example in the solution of Bakhvalov Ch. 3 Q6): split an x86-64 virtual address into its four page-table indices and offset,
 * then walk four given PTEs: physical address of each PTE read, effective permissions, final PA. */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#define PAGEOFFBITS 12
#define PAGEINDEX(va, level) (((uint64_t)(va) >> (PAGEOFFBITS + 9 * (3 - (level)))) & 0x1FF)
#define PTE_P  0x1ull
#define PTE_W  0x2ull
#define PTE_U  0x4ull
#define PTE_NX (1ull << 63)
#define PTE_ADDR(pte) ((pte) & 0x000FFFFFFFFFF000ull)

int main(void) {
    const uint64_t va = 0x00007f123456789aull;
    const uint64_t cr3 = 0x1000;
    const uint64_t pte[4] = {0x0000000001234027ull, 0x0000000002345007ull,
                             0x0000000003456005ull, 0x8000000004567067ull};
    uint64_t table = cr3;
    int present = 1, user = 1, write = 1, exec = 1;
    for (int level = 0; level < 4; ++level) {
        uint64_t idx = PAGEINDEX(va, level);
        printf("L%d index = 0x%03" PRIx64 " (%3" PRIu64 "), PTE read at PA 0x%" PRIx64 "\n",
               4 - level, idx, idx, table + 8 * idx);
        present &= (pte[level] & PTE_P) != 0;
        user &= (pte[level] & PTE_U) != 0;
        write &= (pte[level] & PTE_W) != 0;
        exec &= (pte[level] & PTE_NX) == 0;
        table = PTE_ADDR(pte[level]);
    }
    printf("offset = 0x%03" PRIx64 "\n", va & 0xFFF);
    printf("user read %s, user write %s, user execute %s\n", present && user ? "ok" : "fault",
           present && user && write ? "ok" : "fault", present && user && exec ? "ok" : "fault");
    printf("PA = 0x%" PRIx64 "\n", table | (va & 0xFFF));
    return 0;
}
