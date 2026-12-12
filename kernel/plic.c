#include "kernel.h"
#include "common.h"

void plic(void) {
    // PLIC のレジスタは32bit長なので，uint32_tを使う必要がある
    volatile uint32_t *plic_uart_priority = (volatile uint32_t *)(PLIC_BASE + 0x00000028);
    volatile uint32_t *plic_enable = (volatile uint32_t *)(PLIC_BASE + 0x00002080);
    volatile uint32_t *plic_threshold = (volatile uint32_t *)(PLIC_BASE + 0x00201000);
    volatile uint32_t *plic_claim = (volatile uint32_t *)(PLIC_BASE + 0x00201004);

    printf("plic_uart_priority = %x\n", *plic_uart_priority);
    printf("plic_enable = %x\n", *plic_enable);
    printf("plic_threshold = %x\n", *plic_threshold);
}

void plic_init(void) {
    // PLIC のレジスタは32bit長なので，uint32_tを使う必要がある
    volatile uint32_t *plic_uart_priority = (volatile uint32_t *)(PLIC_BASE + 0x00000028);
    volatile uint32_t *plic_enable = (volatile uint32_t *)(PLIC_BASE + 0x00002080);
    volatile uint32_t *plic_threshold = (volatile uint32_t *)(PLIC_BASE + 0x00201000);
    volatile uint32_t *plic_claim = (volatile uint32_t *)(PLIC_BASE + 0x00201004);

    *plic_uart_priority = 1; // デフォルトで，UART デバイスの priority threshold が7なので，UART からの割り込みは priority 8とする
    *plic_threshold = 0;
    *plic_enable = 0x00000800;

    printf("plic_uart_priority = %x\n", *plic_uart_priority);
    printf("plic_enable = %x\n", *plic_enable);
    printf("plic_threshold = %x\n", *plic_threshold);
}
