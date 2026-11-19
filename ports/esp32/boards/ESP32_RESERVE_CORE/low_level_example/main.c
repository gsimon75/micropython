#include <stdint.h>

#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#include <soc/dport_reg.h>
#include <soc/timer_group_reg.h>

// Bitmask for interrupt lines that belong to a peripheral and whose priority level is 1 (except for NMI)
// See TRM 2.3.2 CPU Interrupt, Table 8
#define XTENSA_LEVEL1_INT_MASK 0x0006373FU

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

extern char _vector_table;
typedef void (*isr_fn_t)(void);
static volatile isr_fn_t cpu_int_handlers[32];


// Primitives for handling special registers

static inline uint32_t
get_CCOUNT(void) {
    uint32_t value;
    __asm__ __volatile__("rsr %0, CCOUNT" : "=a"(value));
    return value;
}

static inline uint32_t
get_INTERRUPT(void) {
    uint32_t value;
    __asm__ __volatile__("rsr %0, INTERRUPT" : "=a"(value));
    return value;
}

static inline uint32_t
get_INTENABLE(void) {
    uint32_t value;
    __asm__ __volatile__("rsr %0, INTENABLE" : "=a"(value));
    return value;
}

static inline void
set_INTENABLE(uint32_t value) {
    __asm__ __volatile__("wsr %0, INTENABLE\n\trsync" :: "a"(value));
}


// Interrupt dispatching

void core1_register_isr(uint32_t cpu_int, isr_fn_t fn) {
    cpu_int &= 31U;
    cpu_int_handlers[cpu_int] = fn;
    set_INTENABLE(get_INTENABLE() | BIT(cpu_int));
}

isr_fn_t core1_unregister_isr(uint32_t cpu_int) {
    cpu_int &= 31U;
    set_INTENABLE(get_INTENABLE() & ~BIT(cpu_int));
    isr_fn_t fn = cpu_int_handlers[cpu_int];
    cpu_int_handlers[cpu_int] = (isr_fn_t)0;
    return fn;
}

void core1_level1_isr(void) {
    uint32_t pending = get_INTENABLE() & get_INTERRUPT() & XTENSA_LEVEL1_INT_MASK;

    while (pending) {
        uint32_t bit = __builtin_ctz(pending);
        pending &= ~BIT(bit);
        if (cpu_int_handlers[bit]) {
            cpu_int_handlers[bit]();
        }
    }
}


// DON'T use `ets_delay_us()`, it relies on a calibration value that is incompatible
// with our memory schema.
static inline void
delay_us(uint32_t us) {
    uint32_t start = get_CCOUNT();
    uint32_t cycles = us * 240U; // 240 cycles @ 240 MHz = 1 us
    while ((get_CCOUNT() - start) < cycles) {
        // busy-wait
    }
}


void my_timer_isr(void) {
    // Clear TG1_T0 interrupt flag
    REG_WRITE(TIMG_INT_CLR_TIMERS_REG(1), TIMG_T0_INT_CLR);
    // Re-enable alarm for the next auto-reload period
    REG_SET_BIT(TIMG_T0CONFIG_REG(1), TIMG_T0_ALARM_EN);
    // Increment counter and toggle GPIO4 every 1000 ms (1.000 s)
    static uint32_t ms = 0;
    ++ms;
    if ((ms % 1000U) == 0U) {
        if (REG_READ(GPIO_OUT_REG) & BIT(4)) {
            REG_WRITE(GPIO_OUT_W1TC_REG, BIT(4));
        } else {
            REG_WRITE(GPIO_OUT_W1TS_REG, BIT(4));
        }
    }
}


int
main(void) {
    SHARED_COUNTER = 0;
    SHARED_MAGIC = 0x12345678;

    // Set Core 1 VECBASE
    __asm__ __volatile__("wsr %0, VECBASE\n\trsync" :: "a"(&_vector_table));

    // set up gpio4 as push-pull output
    REG_SET_FIELD(GPIO_FUNC4_OUT_SEL_CFG_REG, GPIO_FUNC4_OUT_SEL, SIG_GPIO_OUT_IDX);
    REG_WRITE(IO_MUX_GPIO4_REG,
        FIELD_TO_VALUE(FUN_DRV, 2) |
        FIELD_TO_VALUE(MCU_SEL, PIN_FUNC_GPIO));
    REG_CLR_BIT(GPIO_PIN4_REG, GPIO_PIN4_PAD_DRIVER);
    REG_WRITE(GPIO_ENABLE_W1TS_REG, BIT(4));

    // set up the timer
    // 1. Enable Timer Group 1 peripheral clock and release reset
    DPORT_SET_PERI_REG_MASK(DPORT_PERIP_CLK_EN_REG, DPORT_TIMERGROUP1_CLK_EN);
    REG_WRITE(TIMG_WDTWPROTECT_REG(1), TIMG_WDT_WKEY_V);
    REG_WRITE(TIMG_WDTCONFIG0_REG(1), 0);
    REG_WRITE(TIMG_WDTWPROTECT_REG(1), 0);
    DPORT_CLEAR_PERI_REG_MASK(DPORT_PERIP_RST_EN_REG, DPORT_TIMERGROUP1_RST);

    // 2. Configure TG1_T0: stop timer, divider=80 (80 MHz / 80 = 1 MHz), count up, auto-reload, level int
    uint32_t cfg = (80U << TIMG_T0_DIVIDER_S) |
                   TIMG_T0_INCREASE |
                   TIMG_T0_AUTORELOAD |
                   TIMG_T0_LEVEL_INT_EN;
    REG_WRITE(TIMG_T0CONFIG_REG(1), cfg);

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

    while (1) {
        delay_us(2000);
        ++SHARED_COUNTER;
    }
    return 0;
}

