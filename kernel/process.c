#include "kernel.h"
#include "common.h"

struct process *current_proc; // 現在実行中のプロセス
struct process *idle_proc;    // アイドルプロセス
struct process procs[PROCS_MAX];
extern char __kernel_base[];

// コンテキストスイッチを行う．
// prev_sp: 切り替え前プロセスの sp
// next_sp: 次に動作するプロセスの sp
__attribute__((naked)) void switch_context(uint32_t *prev_sp,
                                           uint32_t *next_sp) {
    __asm__ __volatile__(
        // 実行中プロセスのスタックへレジスタを保存
        // 実際には，CPU のレジスタは全プロセスで共通なので，実行プロセスの切替時には，実行コンテキストをメモリに退避させておく必要がある
        // AI によると，RISC-V では汎用レジスタが32本あるが，その呼び出し規約的には，caller-save(呼び出し側が保存すべきレジスタ) レジスタが13本なので，13本だけ保存するようにコンテキストスイッチしている
        "addi sp, sp, -13 * 4\n" // ここで $sp が指しているのは，switch_context() を呼び出したプロセスのスタック
        "sw ra,  0  * 4(sp)\n"
        "sw s0,  1  * 4(sp)\n"
        "sw s1,  2  * 4(sp)\n"
        "sw s2,  3  * 4(sp)\n"
        "sw s3,  4  * 4(sp)\n"
        "sw s4,  5  * 4(sp)\n"
        "sw s5,  6  * 4(sp)\n"
        "sw s6,  7  * 4(sp)\n"
        "sw s7,  8  * 4(sp)\n"
        "sw s8,  9  * 4(sp)\n"
        "sw s9,  10 * 4(sp)\n"
        "sw s10, 11 * 4(sp)\n"
        "sw s11, 12 * 4(sp)\n"

        // スタックポインタの更新&切り替え(これが実質的なプロセス切り替え)
        // a0 は prev_sp，a1 は next_sp が入っている
        "sw sp, (a0)\n" // *prev_sp = sp と同じ．現在のプロセスのスタック位置を保存する．prev_sp はアドレスとして与えられているので，ここでプロセス構造体の sp メンバの値が更新される
        "lw sp, (a1)\n" // sp = *next_sp と同じ．次のプロセスのスタック位置を読み込む

        // 次のプロセスのスタックからレジスタを復元
        "lw ra,  0  * 4(sp)\n"
        "lw s0,  1  * 4(sp)\n"
        "lw s1,  2  * 4(sp)\n"
        "lw s2,  3  * 4(sp)\n"
        "lw s3,  4  * 4(sp)\n"
        "lw s4,  5  * 4(sp)\n"
        "lw s5,  6  * 4(sp)\n"
        "lw s6,  7  * 4(sp)\n"
        "lw s7,  8  * 4(sp)\n"
        "lw s8,  9  * 4(sp)\n"
        "lw s9,  10 * 4(sp)\n"
        "lw s10, 11 * 4(sp)\n"
        "lw s11, 12 * 4(sp)\n"
        "addi sp, sp, 13 * 4\n"
        //"sw sp, (a1)\n" // ここで sp を保存すると，より最新のスタック状態を保持する実装となる
        "ret\n" // j ra と同じ．次のプロセスのスタックから復元した ra レジスタの値にジャンプすることになる
    );
}


// sret 命令(1つ下の権限レベルのモードに遷移する命令)でユーザモードに移行してユーザプログラムを実行
// sret 命令実行時は，sepc レジスタの値が pc にセットされ，モード移行後はそこから実行される
__attribute__((naked)) void user_entry(void) {
    __asm__ __volatile__(
        "csrw sepc, %[sepc]\n"
        "csrw sstatus, %[sstatus]\n"
        "sret\n"
        :
        : [sepc] "r" (USER_BASE),
          [sstatus] "r" (SSTATUS_SPIE | SSTATUS_SUM)
    );
}

// 実行イメージへのポインタとイメージサイズを受け取り，プロセスの初期化処理を行う．
struct process *create_process(const void *image, size_t image_size) {
    // 空いているプロセス管理構造体を探す
    struct process *proc = NULL;
    int i;
    for (i = 0; i < PROCS_MAX; i++) {
        if (procs[i].state == PROC_UNUSED) {
            proc = &procs[i];
            break;
        }
    }

    if (!proc)
        PANIC("no free process slots");

    // switch_context() で復帰できるように、スタックに呼び出し先保存レジスタを積む
    // プロセス管理構造体の stack には，レジスタの途中状態やプロセス内で利用するローカル変数，関数呼び出し時の引数の情報など格納
    // 各プロセスが持つ sp の初期値は，stack の先頭からではなく，stack の最後からになる．なぜなら，スタックは，低アドレスに向かって伸びていくから
    uint32_t *sp = (uint32_t *) &proc->stack[sizeof(proc->stack)];
    *--sp = 0;                      // s11
    *--sp = 0;                      // s10
    *--sp = 0;                      // s9
    *--sp = 0;                      // s8
    *--sp = 0;                      // s7
    *--sp = 0;                      // s6
    *--sp = 0;                      // s5
    *--sp = 0;                      // s4
    *--sp = 0;                      // s3
    *--sp = 0;                      // s2
    *--sp = 0;                      // s1
    *--sp = 0;                      // s0
    *--sp = (uint32_t) user_entry;  // ra

    // プロセスに紐づく第1レベルページテーブルを確保．
    uint32_t *page_table = (uint32_t *) alloc_pages(proc, 1);

    // カーネルのページを各プロセスのページテーブルにもマッピングする
    // この理由は，例外発生時などには，ユーザモードプロセスのページテーブルを用いてカーネルのコードにアクセスする必要があるから
    for (paddr_t paddr = (paddr_t) __kernel_base; paddr < (paddr_t) __free_ram_end; paddr += PAGE_SIZE)
        map_page(proc, page_table, paddr, paddr, PAGE_R | PAGE_W | PAGE_X);

    // virtio ブロックデバイスの MMIO 領域をマッピング
    map_page(proc, page_table, VIRTIO_BLK_PADDR, VIRTIO_BLK_PADDR, PAGE_R | PAGE_W);

    // UART デバイスの MMIO 領域をマッピング
    map_page(proc, page_table, UART_BASE, UART_BASE, PAGE_R | PAGE_W);

    // PLIC の MMIO 領域をマッピング
    map_page(proc, page_table, PLIC_BASE, PLIC_BASE, PAGE_R | PAGE_W);
    map_page(proc, page_table, PLIC_BASE + 0x00002000, PLIC_BASE + 0x00002000, PAGE_R | PAGE_W);
    map_page(proc, page_table, PLIC_BASE + 0x00201000, PLIC_BASE + 0x00201000, PAGE_R | PAGE_W);

    // ページテーブルに，アプリの実行バイナリの仮想->物理の対応を登録する
    // image_size が3ページ分であれば，以下のようになる
    // エントリ1: 仮想 0x1000000 → 物理 0x80265000
    // エントリ2: 仮想 0x1001000 → 物理 0x80266000
    // エントリ3: 仮想 0x1002000 → 物理 0x80267000
    // 先頭アドレスさえ対応付けておけば，あとは，CPU が順番に命令を拾って実行していってくれる
    for (uint32_t off = 0; off < image_size; off += PAGE_SIZE) {
        // printf("Creating process: mapping 0x%x data\n", (uint32_t) image + off);
        paddr_t page = alloc_pages(proc, 1);

        // コピーするデータがページサイズより小さい場合を考慮
        // https://github.com/nuta/operating-system-in-1000-lines/pull/27
        size_t remaining = image_size - off;
        size_t copy_size = PAGE_SIZE <= remaining ? PAGE_SIZE : remaining;

        // 確保した物理ページに，実行イメージ(バイナリ)をコピー
        memcpy((void *) page, image + off, copy_size);
        // printf("  > copied %d bytes binary to physical page 0x%x\n", copy_size, (uint32_t) page);

        // ページテーブルに，仮想アドレスと物理アドレスの対応をマッピング
        // 物理アドレスは，上段で確保した物理ページのアドレス
        map_page(proc, page_table, USER_BASE + off, page,
                 PAGE_U | PAGE_R | PAGE_W | PAGE_X);
        // printf("  > mapped virtual 0x%x to physical 0x%x\n", USER_BASE + off, (uint32_t) page);
    }
    // 各フィールドを初期化
    proc->pid = i + 1;
    proc->state = PROC_RUNNABLE;
    proc->sp = (uint32_t) sp;
    proc->page_table = page_table;
    printf("create_process: PID %d stack end is 0x%x\n", proc->pid, &proc->stack[sizeof(proc->stack)]);
    return proc;
}

// アイドルプロセス(S-Mode 専用)
// 内部で，タイマ割り込み周りの CSR を再設定して，wfi を呼び出す
// トラップハンドラ内で wfi を呼び出しても，トラップハンドラ内でのさらなる割り込み発生は無効化されるため，ハンドラ外で wfi を呼び出す必要がある
void idle_main(void) {
    printf("idle process started.\n");
    while (1)
        ;
}

// アイドルプロセスの初期化処理を行う．
// 通常の create_process() との違いは，ページテーブルを用意しないことと，ra レジスタに idle_main() を設定すること
struct process *create_idle_process(void) {
    // 空いているプロセス管理構造体を探す
    struct process *proc = NULL;
    int i;
    for (i = 0; i < PROCS_MAX; i++) {
        if (procs[i].state == PROC_UNUSED) {
            proc = &procs[i];
            break;
        }
    }

    if (!proc)
        PANIC("no free process slots");

    // switch_context() で復帰できるように、スタックに呼び出し先保存レジスタを積む
    // プロセス管理構造体の stack には，レジスタの途中状態やプロセス内で利用するローカル変数，関数呼び出し時の引数の情報など格納
    // 各プロセスが持つ sp の初期値は，stack の先頭からではなく，stack の最後からになる．なぜなら，スタックは，低アドレスに向かって伸びていくから
    uint32_t *sp = (uint32_t *) &proc->stack[sizeof(proc->stack)];
    *--sp = 0;                      // s11
    *--sp = 0;                      // s10
    *--sp = 0;                      // s9
    *--sp = 0;                      // s8
    *--sp = 0;                      // s7
    *--sp = 0;                      // s6
    *--sp = 0;                      // s5
    *--sp = 0;                      // s4
    *--sp = 0;                      // s3
    *--sp = 0;                      // s2
    *--sp = 0;                      // s1
    *--sp = 0;                      // s0
    *--sp = (uint32_t) idle_main;  // ra
    printf("idle_main addr: %x\n",idle_main);

    // プロセスに紐づく第1レベルページテーブルを確保．
    uint32_t *page_table = (uint32_t *) alloc_pages(proc, 1);

    // カーネルのページを各プロセスのページテーブルにもマッピングする
    // この理由は，例外発生時などには，ユーザモードプロセスのページテーブルを用いてカーネルのコードにアクセスする必要があるから
    for (paddr_t paddr = (paddr_t) __kernel_base; paddr < (paddr_t) __free_ram_end; paddr += PAGE_SIZE)
        map_page(proc, page_table, paddr, paddr, PAGE_R | PAGE_W | PAGE_X);

    // virtio ブロックデバイスの MMIO 領域をマッピング
    map_page(proc, page_table, VIRTIO_BLK_PADDR, VIRTIO_BLK_PADDR, PAGE_R | PAGE_W);

    // UART デバイスの MMIO 領域をマッピング
    map_page(proc, page_table, UART_BASE, UART_BASE, PAGE_R | PAGE_W);

    // PLIC の MMIO 領域をマッピング
    map_page(proc, page_table, PLIC_BASE, PLIC_BASE, PAGE_R | PAGE_W);
    map_page(proc, page_table, PLIC_BASE + 0x00002000, PLIC_BASE + 0x00002000, PAGE_R | PAGE_W);
    map_page(proc, page_table, PLIC_BASE + 0x00201000, PLIC_BASE + 0x00201000, PAGE_R | PAGE_W);

    // 各フィールドを初期化
    proc->pid = i + 1;
    proc->state = PROC_RUNNABLE;
    proc->sp = (uint32_t) sp;
    proc->page_table = page_table; // アイドルプロセスは S-Mode 専用のプロセスなので不要
    return proc;
}

void yield(void) {
    // 実行可能なプロセスを探す
    struct process *next = idle_proc;
    for (int i = 0; i < PROCS_MAX; i++) {
        // 現在実行中のプロセスの次のプロセスから順番に、実行可能なプロセスを探す。見つかったら、そのプロセスを次の実行プロセスとして選ぶ
        struct process *proc = &procs[(current_proc->pid + i) % PROCS_MAX];
        if (proc->state == PROC_RUNNABLE && proc->pid > 0 && proc != current_proc) { // 現在実行中のプロセスは除外
            next = proc;
            break;
        }
    }

    // 現在実行中のプロセス以外に実行可能なプロセスがない場合，アイドルプロセスに切り替える
    if (next == current_proc){
        printf("no runnable process found. switching to idle process.\n");
        return;
    }
    printf("PID:%d selected.\n",next->pid);

    // 次に動かすプロセスのカーネルスタックの初期値を，sscratch レジスタに設定
    // satp レジスタは，「どのページテーブルを使うか」を CPU に伝えるレジスタ
    // また，Sv32 モードでページングを行うことを示すレジスタでもある
    __asm__ __volatile__(
        "sfence.vma\n"
        "csrw satp, %[satp]\n"
        "sfence.vma\n"
        "csrw sscratch, %[sscratch]\n"
        :
        // ページテーブルの切り替え
        : [satp] "r" (SATP_SV32 | ((uint32_t) next->page_table / PAGE_SIZE)),
          [sscratch] "r" ((uint32_t) &next->stack[sizeof(next->stack)])
    );

    // コンテキストスイッチ
    // 現在動いているプロセスを prev，次に動かすプロセスを next として，switch_context() を呼び出す
    struct process *prev = current_proc;
    current_proc = next;
    //printf("yield:before switch_context(): prev->sp=%x, next->sp=%x\n", prev->sp, next->sp);
    //printf("  prev: pid=%d, state=%d, sp=%x, ra=%x\n", prev->pid, prev->state, prev->sp, *(uint32_t *)prev->sp);
    //printf("  next: pid=%d, state=%d, sp=%x, ra=%x\n", next->pid, next->state, next->sp, *(uint32_t *)next->sp);
    //printf("\n\n\n");
    switch_context(&prev->sp, &next->sp);
}
