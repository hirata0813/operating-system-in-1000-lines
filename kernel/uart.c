#include "kernel.h"
#include "common.h"

void uart(void) {
    // デバイスのレジスタには，volatile をつけてアクセスする必要がある
    // なぜなら，デバイスのレジスタは読むたびに状態が変わりうるから
    // volatile なしだと，コンパイラはコード最適化して，ポインタを別のところで使ってないから，1回アクセスするだけのコードにしちゃう，みたいなことが起こる
    volatile uint8_t *uart_lsr = (volatile uint8_t *)(UART_BASE + 5);
    volatile uint8_t *uart_rbr = (volatile uint8_t *)(UART_BASE + 0);

    while (*uart_lsr & 0x01) {
        char c = *uart_rbr;
        printf("rbr = %c\n", c);
    }
}

void uart_init(void) {
    // IER レジスタに1を書き，割り込み線の状態変化が起こるようにする
    volatile uint8_t *uart_ier = (volatile uint8_t *)(UART_BASE + 1);
    *uart_ier = 0x01;
}
