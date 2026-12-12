#include "kernel.h"
#include "common.h"

void plic(void) {
    // PLIC のレジスタは32bit長なので，uint32_tを使う必要がある
    volatile uint32_t *plic_source = (volatile uint32_t *)(PLIC_BASE + 0x00000028);
    volatile uint32_t *plic_enable = (volatile uint32_t *)(PLIC_BASE + 0x00002080);
    volatile uint32_t *plic_threshold = (volatile uint32_t *)(PLIC_BASE + 0x00201000);
    volatile uint32_t *plic_claim = (volatile uint32_t *)(PLIC_BASE + 0x00201004);

    printf("plic_source = %x\n", *plic_source);
    printf("plic_enable = %x\n", *plic_enable);
    printf("plic_threshold = %x\n", *plic_threshold);
}
