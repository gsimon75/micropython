#include <stdint.h>

#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#include <soc/dport_reg.h>
#include <soc/timer_group_reg.h>

#define XTENSA_LEVEL1_INT_MASK 0x0006373FU

#define SHARED_COUNTER (*(volatile uint32_t *)0x3FFFFF00)
#define SHARED_MAGIC   (*(volatile uint32_t *)0x3FFFFF04)
#define SHARED_MAGIC2  (*(volatile uint32_t *)0x3FFFFF08)

/* To check them on the python side:
    print(f"Magic:0x{machine.mem32[0x3FFFFF04] & 0xffffffff:08x}, Counter:{machine.mem32[0x3FFFFF00]}")
*/

#define CPU1_TIMER_INT_NUM 9  // Xtensa CPU Interrupt 9 = Level-1 external interrupt

extern char _vector_table;
typedef void (*isr_fn_t)(void);
static volatile isr_fn_t cpu_int_handlers[32];

void core1_register_isr(uint32_t cpu_int, isr_fn_t fn) {
    cpu_int &= 31U;
    cpu_int_handlers[cpu_int] = fn;

    uint32_t intenable;
    __asm__ __volatile__("rsr %0, INTENABLE" : "=a"(intenable));
    intenable |= (1U << cpu_int);
    __asm__ __volatile__("wsr %0, INTENABLE\n\trsync" :: "a"(intenable));
}

isr_fn_t core1_unregister_isr(uint32_t cpu_int) {
    uint32_t intenable;
    __asm__ __volatile__("rsr %0, INTENABLE" : "=a"(intenable));
    intenable &= ~(1U << cpu_int);
    __asm__ __volatile__("wsr %0, INTENABLE\n\trsync" :: "a"(intenable));

    cpu_int &= 31U;
    isr_fn_t fn = cpu_int_handlers[cpu_int];
    cpu_int_handlers[cpu_int] = (isr_fn_t)0;
    return fn;
}

void core1_level1_isr(void) {
    uint32_t intenable, interrupt;
    __asm__ __volatile__("rsr %0, INTENABLE" : "=a"(intenable));
    __asm__ __volatile__("rsr %0, INTERRUPT" : "=a"(interrupt));
    uint32_t pending = intenable & interrupt & XTENSA_LEVEL1_INT_MASK;

    while (pending) {
        uint32_t bit = __builtin_ctz(pending);
        pending &= ~(1U << bit);
        if (cpu_int_handlers[bit]) {
            cpu_int_handlers[bit]();
        }
    }
}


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
    SHARED_COUNTER = 0xcafe000a; // delete me
    uint32_t start = get_ccount();
    SHARED_COUNTER = 0xcafe000b; // delete me
    uint32_t cycles = us * 240U; // 240 cycles @ 240 MHz = 1 us
    SHARED_COUNTER = 0xcafe000c; // delete me
    SHARED_MAGIC2 = (uint32_t)cpu_int_handlers[9];   // when it's outside
    while ((get_ccount() - start) < cycles) {
        // SHARED_MAGIC2 = (uint32_t)cpu_int_handlers[9];  // when it's inside
        // busy-wait
        SHARED_COUNTER = 0xcafe000d; // delete me
    }
    SHARED_COUNTER = 0xcafe000e; // delete me
}


void my_timer_isr(void) {
    SHARED_MAGIC = 0x12340010;
    // 1. Clear TG1_T0 interrupt flag
    REG_WRITE(TIMG_INT_CLR_TIMERS_REG(1), TIMG_T0_INT_CLR);
    SHARED_MAGIC = 0x12340011;

    // 2. Re-enable alarm for the next auto-reload period
    REG_SET_BIT(TIMG_T0CONFIG_REG(1), TIMG_T0_ALARM_EN);
    SHARED_MAGIC = 0x12340012;

    // 3. Increment counter and toggle GPIO4 every 1000 ms (1.000 s)
    static uint32_t ms = 0;
    ++ms;
    SHARED_MAGIC = 0x12340013;
    if ((ms % 1000U) == 0U) {
        SHARED_MAGIC = 0x12340014;
        if (REG_READ(GPIO_OUT_REG) & BIT(4)) {
            SHARED_MAGIC = 0x12340015;
            REG_WRITE(GPIO_OUT_W1TC_REG, BIT(4));
        } else {
            SHARED_MAGIC = 0x12340016;
            REG_WRITE(GPIO_OUT_W1TS_REG, BIT(4));
        }
        SHARED_MAGIC = 0x12340017;
    }
    SHARED_MAGIC = 0x12340018;
}


int
main(void) {
    SHARED_MAGIC = 0x12345678;
    SHARED_COUNTER = 0xcafebabe;

    // Set Core 1 VECBASE
    __asm__ __volatile__("wsr %0, VECBASE\n\trsync" :: "a"(&_vector_table));

    // set up gpio4 as push-pull output
    REG_SET_FIELD(GPIO_FUNC4_OUT_SEL_CFG_REG, GPIO_FUNC4_OUT_SEL, SIG_GPIO_OUT_IDX);
    REG_WRITE(IO_MUX_GPIO4_REG,
        FIELD_TO_VALUE(FUN_DRV, 2) |
        FIELD_TO_VALUE(MCU_SEL, PIN_FUNC_GPIO));
    REG_CLR_BIT(GPIO_PIN4_REG, GPIO_PIN4_PAD_DRIVER);
    REG_WRITE(GPIO_ENABLE_W1TS_REG, BIT(4));
    SHARED_COUNTER = 0xcafe0000; // delete me

    // set up the timer
    // 1. Enable Timer Group 1 peripheral clock and release reset
    DPORT_SET_PERI_REG_MASK(DPORT_PERIP_CLK_EN_REG, DPORT_TIMERGROUP1_CLK_EN);
    REG_WRITE(TIMG_WDTWPROTECT_REG(1), TIMG_WDT_WKEY_V);
    REG_WRITE(TIMG_WDTCONFIG0_REG(1), 0);
    REG_WRITE(TIMG_WDTWPROTECT_REG(1), 0);
    DPORT_CLEAR_PERI_REG_MASK(DPORT_PERIP_RST_EN_REG, DPORT_TIMERGROUP1_RST);
    SHARED_COUNTER = 0xcafe0001; // delete me

    // 2. Configure TG1_T0: stop timer, divider=80 (80 MHz / 80 = 1 MHz), count up, auto-reload, level int
    uint32_t cfg = (80U << TIMG_T0_DIVIDER_S) |
                   TIMG_T0_INCREASE |
                   TIMG_T0_AUTORELOAD |
                   TIMG_T0_LEVEL_INT_EN;
    REG_WRITE(TIMG_T0CONFIG_REG(1), cfg);
    SHARED_COUNTER = 0xcafe0002; // delete me

    // 3. Load initial counter value = 0
    REG_WRITE(TIMG_T0LOADLO_REG(1), 0);
    REG_WRITE(TIMG_T0LOADHI_REG(1), 0);
    REG_WRITE(TIMG_T0LOAD_REG(1), 1);
    SHARED_COUNTER = 0xcafe0003; // delete me

    // 4. Set alarm = 1000 ticks (1000 us = 1.000 ms)
    REG_WRITE(TIMG_T0ALARMLO_REG(1), 1000);
    REG_WRITE(TIMG_T0ALARMHI_REG(1), 0);
    SHARED_COUNTER = 0xcafe0004; // delete me

    // 5. Clear any pending interrupt and enable TG1_T0 interrupt
    REG_WRITE(TIMG_INT_CLR_TIMERS_REG(1), TIMG_T0_INT_CLR);
    REG_SET_BIT(TIMG_INT_ENA_TIMERS_REG(1), TIMG_T0_INT_ENA);
    SHARED_COUNTER = 0xcafe0005; // delete me

    // register the timer isr handler
    DPORT_WRITE_PERI_REG(DPORT_APP_TG1_T0_LEVEL_INT_MAP_REG, CPU1_TIMER_INT_NUM);
    SHARED_COUNTER = 0xcafe0006; // delete me
    core1_register_isr(CPU1_TIMER_INT_NUM, my_timer_isr);
    SHARED_COUNTER = 0xcafe0007; // delete me

    // 8. Arm alarm and start TG1_T0!
    REG_SET_BIT(TIMG_T0CONFIG_REG(1), TIMG_T0_ALARM_EN | TIMG_T0_EN);

    while (1) {
        SHARED_COUNTER = 0xcafe0008; // delete me
        delay_us(2000);
        SHARED_COUNTER = 0xcafe0009; // delete me
        //++SHARED_COUNTER;
    }
    return 0;
}

