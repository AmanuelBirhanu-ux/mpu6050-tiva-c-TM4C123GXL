// src/startup_gcc.c
#include <stdint.h>

// Reset handler - MUST match ENTRY in linker script
void ResetISR(void)
{
    // Copy data from flash to RAM
    extern uint32_t _etext, _data_start, _data_end;
    extern uint32_t _bss_start, _bss_end;

    uint32_t *src = &_etext;
    uint32_t *dst = &_data_start;

    while (dst < &_data_end)
    {
        *dst++ = *src++;
    }

    // Zero BSS
    dst = &_bss_start;
    while (dst < &_bss_end)
    {
        *dst++ = 0;
    }

    // Call main
    extern int main(void);
    main();

    // Should never return
    while (1)
        ;
}

// Default handler
static void default_handler(void)
{
    while (1)
        ;
}

// Vector table
__attribute__((section(".isr_vector")))
const void *const g_pfnVectors[] = {
    (void *)0x20008000,      // Initial stack pointer
    (void *)ResetISR,        // Reset - MUST match ENTRY
    (void *)default_handler, // NMI
    (void *)default_handler, // HardFault
    (void *)default_handler, // MemManage
    (void *)default_handler, // BusFault
    (void *)default_handler, // UsageFault
    (void *)0,               // Reserved
    (void *)0,               // Reserved
    (void *)0,               // Reserved
    (void *)0,               // Reserved
    (void *)default_handler, // SVCall
    (void *)default_handler, // DebugMonitor
    (void *)0,               // Reserved
    (void *)default_handler, // PendSV
    (void *)default_handler, // SysTick
};