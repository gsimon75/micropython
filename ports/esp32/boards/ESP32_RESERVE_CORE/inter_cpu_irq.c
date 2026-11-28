#include "py/runtime.h"
#include "soc/dport_reg.h"
#include "xtensa/xtruntime.h"

#define CORE0_IPI_CPU_INUM 18

MP_REGISTER_ROOT_POINTER(mp_obj_t inter_cpu_irq_callback);

static void IRAM_ATTR inter_cpu_isr(void *arg) {
    (void)arg;
    DPORT_REG_WRITE(DPORT_CPU_INTR_FROM_CPU_2_REG, 0);
    mp_obj_t cb = MP_STATE_VM(inter_cpu_irq_callback);
    if (cb != NULL && cb != mp_const_none) {
        mp_sched_schedule(cb, mp_const_none);
    }
}

static mp_obj_t inter_cpu_register_handler(mp_obj_t handler_obj) {
    if (handler_obj == mp_const_none) {
        xt_ints_off(1U << CORE0_IPI_CPU_INUM);
        DPORT_REG_WRITE(DPORT_PRO_CPU_INTR_FROM_CPU_2_MAP_REG, 16); // disconnect (route to unused/default 16)
        MP_STATE_VM(inter_cpu_irq_callback) = mp_const_none;
        return mp_const_none;
    }

    if (!mp_obj_is_callable(handler_obj)) {
        mp_raise_TypeError(NULL);
    }

    MP_STATE_VM(inter_cpu_irq_callback) = handler_obj;
    DPORT_REG_WRITE(DPORT_CPU_INTR_FROM_CPU_2_REG, 0);
    xt_set_interrupt_handler(CORE0_IPI_CPU_INUM, inter_cpu_isr, NULL);
    DPORT_REG_WRITE(DPORT_PRO_CPU_INTR_FROM_CPU_2_MAP_REG, CORE0_IPI_CPU_INUM);
    xt_ints_on(1U << CORE0_IPI_CPU_INUM);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(inter_cpu_register_handler_obj, inter_cpu_register_handler);

static mp_obj_t inter_cpu_trigger(void) {
    DPORT_REG_WRITE(DPORT_CPU_INTR_FROM_CPU_3_REG, DPORT_CPU_INTR_FROM_CPU_0);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_0(inter_cpu_trigger_obj, inter_cpu_trigger);

static const mp_rom_map_elem_t inter_cpu_module_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_inter_cpu_irq) },
    { MP_ROM_QSTR(MP_QSTR_register_handler), MP_ROM_PTR(&inter_cpu_register_handler_obj) },
    { MP_ROM_QSTR(MP_QSTR_trigger), MP_ROM_PTR(&inter_cpu_trigger_obj) },
};
static MP_DEFINE_CONST_DICT(inter_cpu_module_globals, inter_cpu_module_globals_table);

const mp_obj_module_t inter_cpu_irq_user_cmodule = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&inter_cpu_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_inter_cpu_irq, inter_cpu_irq_user_cmodule);

