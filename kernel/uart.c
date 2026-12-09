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
        printf("rbr = %x\n", *uart_rbr);
        printf("lsr_after = %x\n", *uart_lsr);
    }
}
