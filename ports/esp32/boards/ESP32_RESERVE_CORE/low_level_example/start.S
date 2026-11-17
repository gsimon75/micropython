    .section .text.boot, "ax"
    .global _boot_vector
    .align 4
_boot_vector:
    j       _start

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

    /* Call C main() using Xtensa windowed call4 */
    movi    a4, main
    callx4  a4

    /* If main() ever returns, halt Core 1 in low-power waiti */
.Lhalt:
    waiti   15
    j       .Lhalt

