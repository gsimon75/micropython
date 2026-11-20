MEMORY
{
    iram_code (RX) : ORIGIN = 0x40078000, LENGTH = 0x8000   /* 32 KiB Pool 1 */
    dram_data (RW) : ORIGIN = 0x3FFE0800, LENGTH = 0x1F700  /* 126 KiB - 256 bytes SRAM1 */
    /* Reserve top 256 bytes of SRAM1 (0x3FFFFF00 - 0x3FFFFFFF) for Core 0 <-> Core 1 shared mailbox */
    mailbox_data (RW) : ORIGIN = 0x3FFFFF00, LENGTH = 0x100    /* 256 bytes at the end of SRAM1 */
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

    /* Define a debug scratch area in the gap between `rom_pro_data` and .text */
    _shared_scratch = 0x3FFE0500;

    _stack_top = 0x3FFFFF00;

    .mailbox (NOLOAD) : ALIGN(4)
    {
        _mailbox_start = .;
        *(.mailbox)
        . = ALIGN(4);
        _mailbox_end = .;
    } > mailbox_data
}

