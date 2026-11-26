#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "pico/stdlib.h"


#include "memory.h"
#include "command.h"
#include "led/led.h"
#include "device/device.h"


int main(void);

extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;

uint32_t data_variable = 100;
uint32_t bss_variable;

static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n", name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

void mem_info(void)
{
    printf("%-10s %-10s %-10s %s\n", "area", "start", "end", "size");
    row("flash", (uintptr_t)XIP_BASE, (uintptr_t)(XIP_BASE + PICO_FLASH_SIZE_BYTES));
    row("sram", (uintptr_t)SRAM_BASE, (uintptr_t)SRAM_END);
    row("rom", (uintptr_t)ROM_BASE, (uintptr_t)(ROM_BASE + 16 * 1024));
    row("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
    row("free", (uintptr_t)&__flash_binary_end, (uintptr_t)(XIP_BASE + PICO_FLASH_SIZE_BYTES));
    row("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
    row("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);
    row("data flash", (uintptr_t)&__etext, (uintptr_t)&__etext + (uintptr_t)&__data_end__ - (uintptr_t)&__data_start__);
    row("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
    row("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    row("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    row("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

    unsigned boot2_size = (unsigned)((uintptr_t)&__boot2_end__ - (uintptr_t)&__boot2_start__);
    unsigned text_size = (unsigned)((uintptr_t)&__etext - (uintptr_t)&__boot2_end__);
    unsigned data_size = (unsigned)((uintptr_t)&__data_end__ - (uintptr_t)&__data_start__);
    unsigned bss_size = (unsigned)((uintptr_t)&__bss_end__ - (uintptr_t)&__bss_start__);

    unsigned flash_image = (unsigned)((uintptr_t)&__flash_binary_end - (uintptr_t)&__flash_binary_start);
    unsigned flash_free = (unsigned)((uintptr_t)(XIP_BASE + PICO_FLASH_SIZE_BYTES) - (uintptr_t)&__flash_binary_end);
    unsigned ram_used = data_size + bss_size;
    unsigned ram_heap = (unsigned)((uintptr_t)&__HeapLimit - (uintptr_t)&__bss_end__);
    unsigned ram_stack = (unsigned)((uintptr_t)&__StackTop - (uintptr_t)&__StackBottom);

    printf("\ntotal\n");
    printf("  %-11s %8u = boot2 %u + text %u + data %u\n", "flash image", flash_image, boot2_size, text_size, data_size);
    printf("  %-11s %8u of %u\n", "flash free", flash_free, (unsigned)PICO_FLASH_SIZE_BYTES);
    printf("  %-11s %8u = data %u + bss %u\n", "ram used", ram_used, data_size, bss_size);
    printf("  %-11s %8u for heap and %u for stack\n", "ram free", ram_heap, ram_stack);
}

void fw_info(void)
{
    data_variable = data_variable + 1;
    bss_variable = bss_variable + 1;
    uint16_t *main_code = (uint16_t *)((uintptr_t)main & ~1u);
    uint16_t *fw_info_code = (uint16_t *)((uintptr_t)fw_info & ~1u);

    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(uint32_t));

    if (heap_variable != NULL){
        *heap_variable = 1951;
    }

    printf("%-15s %-11s %s\n", "object", "address", "value");
    printf("%-15s 0x%08x 0x%04x\n", "main", (unsigned)(uintptr_t)main, (unsigned)*main_code);
    printf("%-15s 0x%08x 0x%04x\n", "fw_info", (unsigned)(uintptr_t)fw_info, (unsigned)*fw_info_code);
    
    printf("%-15s 0x%08x\n", "commands", (unsigned)(uintptr_t)commands);

    for (uint i = 0; i < command_count; i++){
        printf("- %-13s 0x%08x\n", commands[i].name, (unsigned)(uintptr_t)&commands[i].handler);
    }
    
    printf("%-15s 0x%08x %s\n", "DEVICE_PROJECT", (unsigned)(uintptr_t)DEVICE_PROJECT, DEVICE_PROJECT);
    printf("%-15s 0x%08x %s\n", "DEVICE_BOARD", (unsigned)(uintptr_t)DEVICE_BOARD, DEVICE_BOARD);

    printf("%-15s 0x%08x %u\n", "data_variable", (unsigned)(uintptr_t)&data_variable, (unsigned)data_variable);
    printf("%-15s 0x%08x %u\n", "bss_variable", (unsigned)(uintptr_t)&bss_variable, (unsigned)bss_variable);

    printf("%-15s 0x%08x %u\n", "stack_variable", (unsigned)(uintptr_t)&stack_variable, (unsigned)stack_variable);
    printf("%-15s 0x%08x %u\n", "heap_variable", (unsigned)(uintptr_t)heap_variable, (unsigned)*heap_variable);
    free(heap_variable);
}

void boot_info(void)
{
    #define VECTOR_TABLE 0x10000100
    const uint32_t *vectors = (const uint32_t *)VECTOR_TABLE;

    volatile uint32_t *gpio_in = (uint32_t *)(SIO_BASE + SIO_GPIO_IN_OFFSET);
    
    uint32_t led_bit = (*gpio_in >> led_pin()) & 1u;
    uint32_t sdk_led_bit = gpio_get(led_pin());

    uint32_t stack_top = vectors[0];
    uint32_t reset_handler = vectors[1];

    printf("%-14s 0x%08x\n", "vector table", (unsigned)(uintptr_t)vectors);
    printf("  %-12s 0x%08x\n", "stack top", stack_top);
    printf("  %-12s 0x%08x\n", "reset", reset_handler);
    printf("  %-12s 0x%08x\n", "reset (even)", (uint32_t)(reset_handler & ~1u));
    printf("%-14s 0x%08x\n", "gpio in", (unsigned)(uintptr_t)gpio_in);
    printf("  %-12s %1u\n", "led bit", led_bit);
    printf("  %-12s %1u\n", "gpio_get", sdk_led_bit);
}