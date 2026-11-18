MEMORY
{
    iram_code (RX) : ORIGIN = 0x40078000, LENGTH = 0x8000   /* 32 KiB Pool 1 */
    dram_data (RW) : ORIGIN = 0x3FFE0800, LENGTH = 0x1F800  /* 126 KiB SRAM1 */
}

ENTRY(_start)

SECTIONS
{
    .text : ALIGN(4)
    {
        *(.text.boot)
        *(.vectors)
        *(.text.entry)
        *(.text.isr)
        *(.literal .literal.*)
        *(.text .text.*)
        . = ALIGN(4);
    } > iram_code

    /* 32-bit aligned constants only (Pool 1 only supports 32-bit loads) */
    .rodata : ALIGN(4)
    {
        *(.rodata .rodata.*)
        . = ALIGN(4);
    } > dram_data

    .data : ALIGN(4)
    {
        _data_start = .;
        *(.data .data.*)
        . = ALIGN(4);
        _data_end = .;
    } > dram_data

    .bss (NOLOAD) : ALIGN(4)
    {
        _bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > dram_data

    /* Reserve top 256 bytes of SRAM1 (0x3FFFFF00 - 0x3FFFFFFF) for Core 0 <-> Core 1 shared mailbox */
    _shared_mailbox = 0x3FFFFF00;
    _stack_top = 0x3FFFFF00;
}

