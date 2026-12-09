#include "kernel.h"
#include "common.h"

void uart(void) {
    // デバイスのレジスタには，volatile をつけてアクセスする必要がある
    // なぜなら，デバイスのレジスタは読むたびに状態が変わりうるから
    // volatile なしだと，コンパイラはコード最適化して，ポインタを別のところで使ってないから，1回アクセスするだけのコードにしちゃう，みたいなことが起こる
    volatile uint8_t *uart_lsr = (volatile uint8_t *)(UART_BASE + 5);
    while (1) {
        for (int j = 0; j < 1000000000; j++) {
            ;
        }
        printf("lsr = %x\n", *uart_lsr);
    }
}
