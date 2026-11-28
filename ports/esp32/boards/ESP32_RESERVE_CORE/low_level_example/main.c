#include <stdint.h>

#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#include <soc/dport_reg.h>
#include <soc/timer_group_reg.h>

#include "utils.h"

// Designate 2 dwords in our debug scratch region
#define SHARED_COUNTER (*(volatile uint32_t *)0x3FFE0500)
#define SHARED_MAGIC   (*(volatile uint32_t *)0x3FFE0504)
/* To check them on the python side:
    print(f"Counter:{machine.mem32[0x3FFE0500]}, Magic:0x{machine.mem32[0x3FFE0504] & 0xffffffff:08x}")
    or
    print("\n".join([f"mem[0x{i:08x}]=0x{machine.mem32[i]&0xffffffff:08x}" for i in range(0x3fffe0500,0x3ffe0510,4)]))
*/

// The interrupt line we'll route the timer interrupt source to
#define CPU1_TIMER_INT_NUM 9

#define CORE1_IPI_CPU_INUM  18


MAILBOX uint32_t out_data;

// Trigger Core 0 (MicroPython) from Core 1 using IPI Channel 2
static inline void
core1_notify_core0(void) {
    DPORT_REG_WRITE(DPORT_CPU_INTR_FROM_CPU_2_REG, DPORT_CPU_INTR_FROM_CPU_0);
}


void
my_ipi_isr(void) {
    // CPU_INTR_FROM_CPU_2: core1 -> core0
    // CPU_INTR_FROM_CPU_3: core0 -> core1
    DPORT_REG_WRITE(DPORT_CPU_INTR_FROM_CPU_3_REG, 0); // Clear IPI Channel 3 latch inside Core 1 ISR
    ++SHARED_COUNTER;
    if ((SHARED_COUNTER & 0x07) == 0) {
        core1_notify_core0();
    }
}


void
my_timer_isr(void) {
    // Clear TG1_T0 interrupt flag
    REG_WRITE(TIMG_INT_CLR_TIMERS_REG(1), TIMG_T0_INT_CLR);
    // Re-enable alarm for the next auto-reload period
    REG_SET_BIT(TIMG_T0CONFIG_REG(1), TIMG_T0_ALARM_EN);

    /*  The output waveform is 62 ms long
        At the beginning there are 13 triplets each representing 1 input bit: 0 -> 101, 1 -> 100, msb first
        The start bit is 0->101, the stop bit is 1->100, between the packets it's 0 */
    static uint32_t ms = 0;

    // give a sync pulse on gpio5
    switch (ms) {
        case 0:
        REG_WRITE(GPIO_OUT_W1TS_REG, BIT(5));
        break;

        case 1:
        REG_WRITE(GPIO_OUT_W1TC_REG, BIT(5));
        break;

    }

    if (ms < 39) {
        switch (ms % 3) {
            case 0:
            // triplet [1]0x
            REG_WRITE(GPIO_OUT_W1TS_REG, BIT(4));
            break;

            case 1:
            // triplet 1[0]x
            REG_WRITE(GPIO_OUT_W1TC_REG, BIT(4));
            break;

            default: {
                uint32_t bit_idx = ms / 3;
                if (bit_idx == 0) {         // start bit -> triplet 10[1]
                    REG_WRITE(GPIO_OUT_W1TS_REG, BIT(4));
                }
                else if (bit_idx == 12) {   // stop bit -> triplet 10[0]
                    REG_WRITE(GPIO_OUT_W1TC_REG, BIT(4));
                }
                else if (out_data & (0x800 >> bit_idx)) { // data bits, NOTE: bit_idx = 1..11, NOT 0..10
                    // 1 -> 10[0]
                    REG_WRITE(GPIO_OUT_W1TC_REG, BIT(4));
                }
                else {
                    // 0 -> 10[1]
                    REG_WRITE(GPIO_OUT_W1TS_REG, BIT(4));
                }
                break;
            }
        }
    }
    // between packets do nothing, the stop bit left it at 0

    if (++ms >= 62) {
        ms = 0;
    }
}


int
main(void) {
    SHARED_COUNTER = 0;
    SHARED_MAGIC = 0x12345678;
    out_data = 0;

    // set up gpio4 as push-pull output
    REG_SET_FIELD(GPIO_FUNC4_OUT_SEL_CFG_REG, GPIO_FUNC4_OUT_SEL, SIG_GPIO_OUT_IDX);
    REG_WRITE(IO_MUX_GPIO4_REG,
        FIELD_TO_VALUE(FUN_DRV, 2) |
        FIELD_TO_VALUE(MCU_SEL, PIN_FUNC_GPIO));
    REG_CLR_BIT(GPIO_PIN4_REG, GPIO_PIN4_PAD_DRIVER);
    REG_WRITE(GPIO_ENABLE_W1TS_REG, BIT(4));

    // set up gpio5 as push-pull output
    REG_SET_FIELD(GPIO_FUNC5_OUT_SEL_CFG_REG, GPIO_FUNC5_OUT_SEL, SIG_GPIO_OUT_IDX);
    REG_WRITE(IO_MUX_GPIO5_REG,
        FIELD_TO_VALUE(FUN_DRV, 2) |
        FIELD_TO_VALUE(MCU_SEL, PIN_FUNC_GPIO));
    REG_CLR_BIT(GPIO_PIN5_REG, GPIO_PIN5_PAD_DRIVER);
    REG_WRITE(GPIO_ENABLE_W1TS_REG, BIT(5));

    // set up the timer
    // 1. Enable Timer Group 1 peripheral clock and release reset
    DPORT_SET_PERI_REG_MASK(DPORT_PERIP_CLK_EN_REG, DPORT_TIMERGROUP1_CLK_EN);
    REG_WRITE(TIMG_WDTWPROTECT_REG(1), TIMG_WDT_WKEY_V);
    REG_WRITE(TIMG_WDTCONFIG0_REG(1), 0);
    REG_WRITE(TIMG_WDTWPROTECT_REG(1), 0);
    DPORT_CLEAR_PERI_REG_MASK(DPORT_PERIP_RST_EN_REG, DPORT_TIMERGROUP1_RST);

    // 2. Configure TG1_T0: stop timer, divider=80 (80 MHz / 80 = 1 MHz), count up, auto-reload, level int
    REG_WRITE(TIMG_T0CONFIG_REG(1),
        (80U << TIMG_T0_DIVIDER_S) |
        TIMG_T0_INCREASE |
        TIMG_T0_AUTORELOAD |
        TIMG_T0_LEVEL_INT_EN
    );

    // 3. Load initial counter value = 0
    REG_WRITE(TIMG_T0LOADLO_REG(1), 0);
    REG_WRITE(TIMG_T0LOADHI_REG(1), 0);
    REG_WRITE(TIMG_T0LOAD_REG(1), 1);

    // 4. Set alarm = 1000 ticks (1000 us = 1.000 ms)
    REG_WRITE(TIMG_T0ALARMLO_REG(1), 1000);
    REG_WRITE(TIMG_T0ALARMHI_REG(1), 0);

    // 5. Clear any pending interrupt and enable TG1_T0 interrupt
    REG_WRITE(TIMG_INT_CLR_TIMERS_REG(1), TIMG_T0_INT_CLR);
    REG_SET_BIT(TIMG_INT_ENA_TIMERS_REG(1), TIMG_T0_INT_ENA);

    // register the timer isr handler
    DPORT_WRITE_PERI_REG(DPORT_APP_TG1_T0_LEVEL_INT_MAP_REG, CPU1_TIMER_INT_NUM);
    core1_register_isr(CPU1_TIMER_INT_NUM, my_timer_isr);

    // 8. Arm alarm and start TG1_T0!
    REG_SET_BIT(TIMG_T0CONFIG_REG(1), TIMG_T0_ALARM_EN | TIMG_T0_EN);

    core1_register_isr(CORE1_IPI_CPU_INUM, my_ipi_isr);
    DPORT_REG_WRITE(DPORT_CPU_INTR_FROM_CPU_3_REG, 0); // Clear any stale latch
    DPORT_REG_WRITE(DPORT_APP_CPU_INTR_FROM_CPU_3_MAP_REG, CORE1_IPI_CPU_INUM); // Route ETS_FROM_CPU_INTR3_SOURCE -> Core 1 (APP_CPU) CPU Interrupt CORE1_IPI_CPU_INUM


    /*while (1) {
        WAITI0();
        ++SHARED_COUNTER;
    }*/
    while (1) {
        delay_us(10000000);
        REG_WRITE(GPIO_OUT_W1TS_REG, BIT(20));
        MEMW();
        REG_WRITE(GPIO_OUT_W1TC_REG, BIT(20));
        MEMW();
        //++SHARED_COUNTER;
    }
    return 0;
}
