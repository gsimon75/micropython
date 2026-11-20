#include <stdint.h>

#include <soc/soc.h>
//#include <soc/gpio_reg.h>
//#include <soc/gpio_sig_map.h>
//#include <soc/io_mux_reg.h>
//#include <soc/dport_reg.h>
//#include <soc/timer_group_reg.h>

#include "utils.h"


// Bitmask for interrupt lines that belong to a peripheral and whose priority level is 1 (except for NMI)
// See TRM 2.3.2 CPU Interrupt, Table 8
#define XTENSA_LEVEL1_INT_MASK 0x0006373FU

extern char _vector_table;
extern volatile isr_fn_t cpu_int_handlers[];

volatile isr_fn_t cpu_int_handlers[32];


void
core1_register_isr(uint32_t cpu_int, isr_fn_t fn) {
    cpu_int &= 31U;
    cpu_int_handlers[cpu_int] = fn;
    set_INTENABLE(get_INTENABLE() | BIT(cpu_int));
}

isr_fn_t
core1_unregister_isr(uint32_t cpu_int) {
    cpu_int &= 31U;
    set_INTENABLE(get_INTENABLE() & ~BIT(cpu_int));
    isr_fn_t fn = cpu_int_handlers[cpu_int];
    cpu_int_handlers[cpu_int] = (isr_fn_t)0;
    return fn;
}

void
core1_level1_isr(void) {
    uint32_t pending = get_INTENABLE() & get_INTERRUPT() & XTENSA_LEVEL1_INT_MASK;
    while (pending) {
        uint32_t bit = __builtin_ctz(pending);
        pending &= ~BIT(bit);
        if (cpu_int_handlers[bit]) {
            cpu_int_handlers[bit]();
        }
    }
}
