#include <stdint.h>

#define SHARED_COUNTER (*(volatile uint32_t *)0x3FFFFF00)
#define SHARED_MAGIC   (*(volatile uint32_t *)0x3FFFFF04)

static inline uint32_t get_ccount(void) {
    uint32_t ccount;
    __asm__ __volatile__("rsr %0, CCOUNT" : "=a"(ccount));
    return ccount;
}

int main(void) {
    SHARED_MAGIC = 0x12345678;
    uint32_t counter = 0;
    uint32_t last = get_ccount();

    while (1) {
        // 240,000 cycles @ 240 MHz = 1 ms
        if ((get_ccount() - last) >= 240000U) {
            last += 240000U;
            SHARED_COUNTER = ++counter;
        }
    }
    return 0;
}

