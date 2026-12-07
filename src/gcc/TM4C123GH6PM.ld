/*===========================================================================
 * TM4C123GH6PM.ld - Linker Script for Texas Instruments TM4C123GH6PM
 *===========================================================================*/

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00000000, LENGTH = 256K
    SRAM (rwx) : ORIGIN = 0x20000000, LENGTH = 32K
}

ENTRY(ResetISR)

SECTIONS
{
    .text : {
        KEEP(*(.isr_vector))
        *(.text*)
        *(.rodata*)
        _etext = .;
    } > FLASH

    .data : AT(_etext) {
        _data_start = .;
        *(.data*)
        _data_end = .;
    } > SRAM

    .bss : {
        _bss_start = .;
        *(.bss*)
        *(COMMON)
        _bss_end = .;
    } > SRAM

    .heap : {
        . = ALIGN(8);
        _heap_start = .;
        . += 4096;
        _heap_end = .;
    } > SRAM

    .stack : {
        . = ALIGN(8);
        _stack_start = .;
        . += 4096;
        _stack_end = .;
    } > SRAM

    /* DEFINE _end for sbrk - points to end of heap */
    _end = _heap_start;

    /DISCARD/ : {
        *(.ARM.exidx*)
        *(.ARM.extab*)
    }
}

PROVIDE(__StackTop = _stack_end);
PROVIDE(__StackLimit = _stack_start);
PROVIDE(__heap_start = _heap_start);
PROVIDE(__heap_end = _heap_end);
PROVIDE(_end = _heap_start);