#include "kernel.h"
#include "common.h"

void uart(void) {
    // デバイスのレジスタには，volatile をつけてアクセスする必要がある
    // なぜなら，デバイスのレジスタは読むたびに状態が変わりうるから
    // volatile なしだと，コンパイラはコード最適化して，ポインタを別のところで使ってないから，1回アクセスするだけのコードにしちゃう，みたいなことが起こる
    volatile uint8_t *uart_lsr = (volatile uint8_t *)(UART_BASE + 5);
    volatile uint8_t *uart_rbr = (volatile uint8_t *)(UART_BASE + 0);

    while (1) {
        // データが届くまでポーリングし続ける
        while ((*uart_lsr & 0x01) == 0) {
            ;
        }
        // データが届いたら，それを read
        printf("lsr_before = %x\n", *uart_lsr);
        printf("rbr = %c\n", *uart_rbr);
        printf("lsr_after = %x\n", *uart_lsr);
    }
}

void uart_init(void) {
    // IER レジスタに1を書き，割り込み線の状態変化が起こるようにする
    volatile uint8_t *uart_ier = (volatile uint8_t *)(UART_BASE + 1);
    *uart_ier = 0x01;
}
