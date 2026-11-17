#include <stdint.h>

#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>

#define SHARED_MAGIC   (*(volatile uint32_t *)0x3FFFFF04)
#define SHARED_COUNTER (*(volatile uint32_t *)0x3FFFFF00)
/* To check them on the python side:
    print(f"Magic:{hex(machine.mem32[0x3FFFFF04])}, Counter:{machine.mem32[0x3FFFFF00]}")
*/


static inline uint32_t
get_ccount(void) {
    uint32_t ccount;
    __asm__ __volatile__("rsr %0, CCOUNT" : "=a"(ccount));
    return ccount;
}


// DON'T use `ets_delay_us()`, it relies on a calibration value that is incompatible
// with our memory schema.
static inline void
delay_us(uint32_t us) {
    uint32_t start = get_ccount();
    uint32_t cycles = us * 240U; // 240 cycles @ 240 MHz = 1 us
    while ((get_ccount() - start) < cycles) {
        // busy-wait
    }
}


int
main(void) {
    SHARED_MAGIC = 0x12345678;
    uint32_t counter = 0;
    uint32_t last = get_ccount();

    // set up gpio4 as push-pull output
    REG_SET_FIELD(GPIO_FUNC4_OUT_SEL_CFG_REG, GPIO_FUNC4_OUT_SEL, SIG_GPIO_OUT_IDX);
    REG_WRITE(IO_MUX_GPIO4_REG,
        FIELD_TO_VALUE(FUN_DRV, 2) |
        FIELD_TO_VALUE(MCU_SEL, PIN_FUNC_GPIO));
    REG_CLR_BIT(GPIO_PIN4_REG, GPIO_PIN4_PAD_DRIVER);
    REG_WRITE(GPIO_ENABLE_W1TS_REG, BIT(4));

    while (1) {
        //delay_us(1000);
        uint32_t prev_state = (SHARED_COUNTER >> 10) & 1;
        ++SHARED_COUNTER;
        uint32_t cur_state = (SHARED_COUNTER >> 10) & 1;

        if (!prev_state && cur_state) {
            REG_WRITE(GPIO_OUT_W1TS_REG, BIT(4));
        }
        else if (prev_state && !cur_state) {
            REG_WRITE(GPIO_OUT_W1TC_REG, BIT(4));
        }
    }
    return 0;
}

