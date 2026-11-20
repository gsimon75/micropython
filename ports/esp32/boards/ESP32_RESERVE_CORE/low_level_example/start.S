    .section .text.boot, "ax"
    .global _boot_vector
    .align 4
_boot_vector:
    j       _start


    .section .vectors, "ax"
    .align 1024
    .global _vector_table

    // Table of Interrupt Priority Levels, see ISA Table 4-65 and core-isa.h
_vector_table:  /* Dynamic Vector Group */
    .org _vector_table + 0x000 /* WindowOverflow4 or OF4 */
    s32e    a0, a5, -16
    s32e    a1, a5, -12
    s32e    a2, a5, -8
    s32e    a3, a5, -4
    rfwo

    .org _vector_table + 0x040 /* WindowUnderflow4 or UF4 */
    l32e    a0, a5, -16
    l32e    a1, a5, -12
    l32e    a2, a5, -8
    l32e    a3, a5, -4
    rfwu

    .org _vector_table + 0x080 /* WindowOverflow8 or OF8 */
    s32e    a0, a9, -16
    l32e    a0, a1, -12
    s32e    a1, a9, -12
    s32e    a2, a9, -8
    s32e    a3, a9, -4
    s32e    a4, a0, -32
    s32e    a5, a0, -28
    s32e    a6, a0, -24
    s32e    a7, a0, -20
    rfwo

    .org _vector_table + 0x0C0 /* WindowUnderflow8 or UF8 */
    l32e    a0, a9, -16
    l32e    a1, a9, -12
    l32e    a2, a9, -8
    l32e    a7, a1, -12 // these were swapped
    l32e    a3, a9, -4  //
    l32e    a4, a7, -32
    l32e    a5, a7, -28
    l32e    a6, a7, -24
    l32e    a7, a7, -20
    rfwu

    .org _vector_table + 0x100 /* WindowOverflow12 or OF12 */
    s32e    a0,  a13, -16
    l32e    a0,  a1,  -12
    s32e    a1,  a13, -12
    s32e    a2,  a13, -8
    s32e    a3,  a13, -4
    s32e    a4,  a0,  -48
    s32e    a5,  a0,  -44
    s32e    a6,  a0,  -40
    s32e    a7,  a0,  -36
    s32e    a8,  a0,  -32
    s32e    a9,  a0,  -28
    s32e    a10, a0,  -24
    s32e    a11, a0,  -20
    rfwo

    .org _vector_table + 0x140 /* WindowUnderflow12 or UF12 */
    l32e    a0,  a13, -16
    l32e    a1,  a13, -12
    l32e    a2,  a13, -8
    l32e    a11, a1,  -12   // these were swapped
    l32e    a3,  a13, -4    //
    l32e    a4,  a11, -48
    l32e    a5,  a11, -44
    l32e    a6,  a11, -40
    l32e    a7,  a11, -36
    l32e    a8,  a11, -32
    l32e    a9,  a11, -28
    l32e    a10, a11, -24
    l32e    a11, a11, -20
    rfwu

    .org _vector_table + 0x180 /* Level1InterruptVector or InterruptVector[2] or INTLEVEL2 */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340180
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .
    
    .org _vector_table + 0x1c0 /* InterruptVector[3] or INTLEVEL3 */
    movi    a14, 0x3FFE0500
    movi    a15, 0x123401c0
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .
    
    .org _vector_table + 0x200 /* InterruptVector[4] or INTLEVEL4 */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340200
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .
    .org _vector_table + 0x240 /* InterruptVector[5] or INTLEVEL5 */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340240
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .
    
    .org _vector_table + 0x280 /* InterruptVector[6] or INTLEVEL6 or DEBUG */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340280
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .

    .org _vector_table + 0x2c0 /* InterruptVector[7] or INTLEVEL7 or NMI */
    movi    a14, 0x3FFE0500
    movi    a15, 0x123402c0
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .

    .org _vector_table + 0x300 /* KernelExceptionVector or KERNEL */
    wsr     a0, EXCSAVE1
    rsr     a0, EXCCAUSE
    addi    a0, a0, -4
    bnez    a0, _real_fault
    j       _level1_isr_entry   /* EXCCAUSE == 4 -> Level-1 Interrupt! */

_real_fault:
    /* Any other EXCCAUSE != 4 is a real fault: log EPC1, EXCCAUSE, EXCVADDR and halt */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340300
    s32i    a15, a14, 0
    rsr     a15, EPC1
    s32i    a15, a14, 4
    rsr     a15, EXCCAUSE
    s32i    a15, a14, 8
    rsr     a15, EXCVADDR
    s32i    a15, a14, 12
    memw
    waiti   15
    j       .

    .org _vector_table + 0x340 /* UserExceptionVector or USER */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340340
    s32i    a15, a14, 0
    memw
    waiti   15
    j       .

    .org _vector_table + 0x380 /* there is no such vector */
    movi    a14, 0x3FFE0500
    movi    a15, 0x12340380
    s32i    a15, a14, 0
    rsr     a15, DEPC
    s32i    a15, a14, 4
    rsr     a15, EXCCAUSE
    s32i    a15, a14, 8
    memw
    waiti   15
    j       .

    .org _vector_table + 0x3c0 /* DoubleExceptionVector or DOUBLEEXC */
    movi    a14, 0x3FFE0500
    movi    a15, 0x123403C0
    s32i    a15, a14, 0
    rsr     a15, DEPC
    s32i    a15, a14, 4
    rsr     a15, EXCCAUSE
    s32i    a15, a14, 8
    memw
    waiti   15
    j       .


    .section .text.isr, "ax"
    .align 4
_level1_isr_entry:
    /* Allocate 80-byte frame (16-byte aligned):
       [a1 + 0 .. 59]  = saved a2..a15, SAR
       [a1 + 64 .. 79] = interrupted function's original base-save area ([old_a1 - 16 .. -1]) */
    addi    a1, a1, -80
    s32i    a2, a1, 0
    s32i    a3, a1, 4

    /* Propagate Xtensa window base-save area to [new_a1 - 16] and [new_a1 - 12] */
    l32i    a2, a1, 64        /* [old_a1 - 16] */
    l32i    a3, a1, 68        /* [old_a1 - 12] */
    s32e    a2, a1, -16
    s32e    a3, a1, -12

    /* Save remaining general-purpose registers and SAR */
    s32i    a4, a1, 8
    s32i    a5, a1, 12
    s32i    a6, a1, 16
    s32i    a7, a1, 20
    s32i    a8, a1, 24
    s32i    a9, a1, 28
    s32i    a10, a1, 32
    s32i    a11, a1, 36
    s32i    a12, a1, 40
    s32i    a13, a1, 44
    s32i    a14, a1, 48
    s32i    a15, a1, 52
    rsr     a2, SAR
    s32i    a2, a1, 56

    /* Restore interrupted a0 from EXCSAVE1 BEFORE clearing EXCM */
    rsr     a0, EXCSAVE1

    /* Clear EXCM (bit 4), set INTLEVEL=1, keep WOE=1 and UM=0 (0x00040001) */
    movi    a2, 0x00040001
    wsr     a2, PS
    rsync

    /* Call C dispatcher: void core1_level1_isr(void) */
    movi    a4, core1_level1_isr
    callx4  a4

    /* Re-assert EXCM=1 (0x00040010) before restoring registers */
    movi    a2, 0x00040010
    wsr     a2, PS
    rsync

    /* Save restored a0 back to EXCSAVE1 for final rfe */
    wsr     a0, EXCSAVE1

    /* Restore SAR and a2..a15 */
    l32i    a2, a1, 56
    wsr     a2, SAR
    l32i    a2, a1, 0
    l32i    a3, a1, 4
    l32i    a4, a1, 8
    l32i    a5, a1, 12
    l32i    a6, a1, 16
    l32i    a7, a1, 20
    l32i    a8, a1, 24
    l32i    a9, a1, 28
    l32i    a10, a1, 32
    l32i    a11, a1, 36
    l32i    a12, a1, 40
    l32i    a13, a1, 44
    l32i    a14, a1, 48
    l32i    a15, a1, 52

    addi    a1, a1, 80
    rsr     a0, EXCSAVE1
    rfe


    .section .text.entry, "ax"
    .global _start
    .align 4
_start:
    /* Set PS: WOE=1 (bit 18), UM=0 (bit 5), INTLEVEL=0 (bits 3:0) -> 0x00040020 */
    movi    a2, 0x00040000
    wsr     a2, PS
    rsync

    /* Clear WINDOWBASE and set WINDOWSTART = 1 */
    movi    a2, 0
    wsr     a2, WINDOWBASE
    rsync
    movi    a2, 1
    wsr     a2, WINDOWSTART
    rsync

    /* Enable Coprocessor 0 (Hardware FPU) */
    movi    a2, 1
    wsr     a2, CPENABLE
    rsync

    /* Set stack pointer (a1) to _stack_top (0x3FFFFF00) */
    movi    a1, _stack_top

    /* Zero .bss */
    movi    a2, _bss_start
    movi    a3, _bss_end
    movi    a4, 0
.Lzero_bss:
    bgeu    a2, a3, .Lbss_done
    s32i    a4, a2, 0
    addi    a2, a2, 4
    j       .Lzero_bss
.Lbss_done:

    /* Set Core1 VECBASE */
    movi a4, _vector_table
    wsr a4, VECBASE
    rsync

    /* Call C main() using Xtensa windowed call4 */
    movi    a4, main
    callx4  a4

    /* If main() ever returns, halt Core 1 in low-power waiti */
.Lhalt:
    waiti   15
    j       .Lhalt

