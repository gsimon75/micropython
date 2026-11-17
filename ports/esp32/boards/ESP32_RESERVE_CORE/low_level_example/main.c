#include <stdint.h>

#define SHARED_MAGIC   (*(volatile uint32_t *)0x3FFFFF04)
#define SHARED_COUNTER (*(volatile uint32_t *)0x3FFFFF00)
/* To check them on the python side:
    print(f"Magic:{hex(machine.mem32[0x3FFFFF04])}, Counter:{machine.mem32[0x3FFFFF00]}")
*/

void ets_delay_us(uint32_t us); // rom/ets_sys.h would define it, but it relies on sdkconfig.h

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
#if 0
        // 240,000 cycles @ 240 MHz = 1 ms
        if ((get_ccount() - last) >= 240000U) {
            last += 240000U;
            SHARED_COUNTER = ++counter;
        }
#else
        ets_delay_us(1000);
        ++SHARED_COUNTER;
#endif
    }
    return 0;
}

