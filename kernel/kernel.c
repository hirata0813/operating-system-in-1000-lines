#include "kernel.h"
#include "common.h"

extern char __bss[], __bss_end[], __stack_top[]; // リンカスクリプトで定義されているシンボル
extern char _binary_shell_bin_start[], _binary_shell_bin_size[]; // shell.bin.o に入っているシンボル
extern char _binary_hello_bin_start[], _binary_hello_bin_size[];

void delay(void) {
    for (int i = 0; i < 30000000; i++)
        __asm__ __volatile__("nop"); // 何もしない命令
}

void kernel_main(void) {
    memset(__bss, 0, (size_t) __bss_end - (size_t) __bss);
    WRITE_CSR(stvec, (uint32_t) kernel_entry);
    printf("===== Kernel Start =====\n");
    printf("__free_ram: %x, __free_ram_end: %x\n", (paddr_t) __free_ram, (paddr_t) __free_ram_end);

    // page_owners を初期化(全ページ未割り当てという状態を作る)
    page_owners_init();

    virtio_blk_init();
    fs_init();
    uart_init();
    plic_init();
    rb_init(&uart_buffer);

    // タイマ割り込みを有効化
    //enable_timer_interrupt();

    // mtimecmp レジスタの値を初期化
    //set_next_timer_interrupt();

    rb_push(&uart_buffer, 10);
    rb_push(&uart_buffer, 20);
    rb_push(&uart_buffer, 30);
    rb_push(&uart_buffer, 40);

    uint8_t val = 0;
    while (rb_pop(&uart_buffer, &val)) {
        ;
    }

    idle_proc = create_idle_process();
    idle_proc->pid = 0;

    // UART デバイスのレジスタを読み書きできるか確認

    struct process* shell_proc = create_process(_binary_shell_bin_start, (size_t) _binary_shell_bin_size);
    struct process* hello_proc = create_process(_binary_hello_bin_start, (size_t) _binary_hello_bin_size);
    current_proc = shell_proc;

    // カレントプロセスをシェルとして，yield()を使わず直接シェルへ切り替える
    // カレントプロセスをアイドルプロセスにして yield() により切り替えると，switch_context()内でアイドルプロセスの ra レジスタが汚染されるため，それを防ぐ
    uint32_t boot_sp;  // 使い捨て(二度と読み出されない)

    __asm__ __volatile__(
        "sfence.vma\n"
        "csrw satp, %[satp]\n"
        "sfence.vma\n"
        "csrw sscratch, %[sscratch]\n"
        :
        : [satp] "r" (SATP_SV32 | ((uint32_t) shell_proc->page_table / PAGE_SIZE)),
          [sscratch] "r" ((uint32_t) &shell_proc->stack[sizeof(shell_proc->stack)])
    );
    switch_context(&boot_sp, &shell_proc->sp);

    PANIC("switched to idle process");
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(void) {
    __asm__ __volatile__(
        "mv sp, %[stack_top]\n"
        "j kernel_main\n"
        :
        : [stack_top] "r" (__stack_top)
    );
}
