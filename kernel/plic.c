#include "kernel.h"
#include "common.h"

#define SIE_SEIE   (1 << 9)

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

    // PLIC では，各 IRQ ごとに，priority と threshold がある
    // priority > threshold の場合のみ，その IRQ をターゲットへ通せる
    *plic_uart_priority = 1;
    *plic_threshold = 0;

    // IRQ 10(UART)の割り込みを許可する場合，10bit目を立てる
    *plic_enable = 0x00000400;

    // sie レジスタの SEIE ビットをセットして，外部割込を処理できるようにする
    uint32_t sie = READ_CSR(sie);
    WRITE_CSR(sie, sie | SIE_SEIE);

    uint32_t sip = READ_CSR(sip);
    printf("sip reg = %x\n", sip);

    printf("plic_uart_priority = %x\n", *plic_uart_priority);
    printf("plic_enable = %x\n", *plic_enable);
    printf("plic_threshold = %x\n", *plic_threshold);
}
