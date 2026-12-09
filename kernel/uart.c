#include "kernel.h"
#include "common.h"

void uart(void) {
    // SCR レジスタの読み書きテスト

    // デバイスのレジスタには，volatile をつけてアクセスする必要がある
    // なぜなら，デバイスのレジスタは読むたびに状態が変わりうるから
    // volatile なしだと，コンパイラはコード最適化して，uart_scr を別のところで使ってないから，1回アクセスするだけのコードにしちゃう，みたいなことが起こる
    volatile uint8_t *uart_scr = (volatile uint8_t *)(UART_BASE + 7);

    *uart_scr = 0xA5;
    printf("scr = %x\n", *uart_scr);
}
