#ifndef UTILS_H
#define UTILS_H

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


static inline void
WAITI0(void) {
    __asm__ __volatile__("waiti 0");
}


static inline void
MEMW(void) {
    __asm__ __volatile__("memw");
}


// Placing variables into the mailbox section

#define MAILBOX volatile __attribute__((section(".mailbox")))
// Usage: MAILBOX uint32_t yadda, boo;


// Interrupt dispatching

typedef void (*isr_fn_t)(void);
void core1_register_isr(uint32_t cpu_int, isr_fn_t fn);
isr_fn_t core1_unregister_isr(uint32_t cpu_int);


// Miscellaneous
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

#endif // UTILS_H
