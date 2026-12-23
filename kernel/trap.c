#include "kernel.h"
#include "common.h"

// kernel_entry 関数の先頭アドレスを，stvec レジスタ(例外ハンドラのアドレスを示すレジスタ)に後ほどセットする
// 最初に，sscratch レジスタ(カーネルが自由に使えるレジスタ)を用いて，例外発生時のスタックポインタを保存しておく(ユーザランドプログラムなどが使っていたローカル変数などの状態を保存しておくため)
// プロセスごとにカーネルスタックを持っているため，例外発生時には，実行中プロセスのカーネルスタックを sscratch レジスタから取り出して，sp レジスタにセットする必要がある
// pc などの保存は，RISC-V では CPU が自動でやってくれるが，スタックの保存は自分でやる必要がある

/* 8章と10章の例外ハンドラの実装の違い
    8章
        sp: 例外発生時のスタック(そのままずらして退避領域に使う) 
        sscratch: sp の保存場所(ここが安全な領域だと信じている)
    10章
        最初に，sp と sscratch を入れ替えている．入れ替え後は，以下の役目を担う
        sp: 実行中プロセスのカーネルスタックのアドレス(プロセス生成時に用意された安全領域)
        sscratch: 例外発生時のスタック
    一言で言うと，例外発生時のレジスタ保存領域を，安全な場所にした，という違いがある
*/

__attribute__((naked))
__attribute__((aligned(4)))
void kernel_entry(void) {
    __asm__ __volatile__(
        // sscratch: 例外発生時のスタックポインタが入る
        // sp: 実行中プロセスのカーネルスタックのアドレスが入る
        "csrrw sp, sscratch, sp\n"

        "addi sp, sp, -4 * 31\n"
        "sw ra,  4 * 0(sp)\n"
        "sw gp,  4 * 1(sp)\n"
        "sw tp,  4 * 2(sp)\n"
        "sw t0,  4 * 3(sp)\n"
        "sw t1,  4 * 4(sp)\n"
        "sw t2,  4 * 5(sp)\n"
        "sw t3,  4 * 6(sp)\n"
        "sw t4,  4 * 7(sp)\n"
        "sw t5,  4 * 8(sp)\n"
        "sw t6,  4 * 9(sp)\n"
        "sw a0,  4 * 10(sp)\n"
        "sw a1,  4 * 11(sp)\n"
        "sw a2,  4 * 12(sp)\n"
        "sw a3,  4 * 13(sp)\n"
        "sw a4,  4 * 14(sp)\n"
        "sw a5,  4 * 15(sp)\n"
        "sw a6,  4 * 16(sp)\n"
        "sw a7,  4 * 17(sp)\n"
        "sw s0,  4 * 18(sp)\n"
        "sw s1,  4 * 19(sp)\n"
        "sw s2,  4 * 20(sp)\n"
        "sw s3,  4 * 21(sp)\n"
        "sw s4,  4 * 22(sp)\n"
        "sw s5,  4 * 23(sp)\n"
        "sw s6,  4 * 24(sp)\n"
        "sw s7,  4 * 25(sp)\n"
        "sw s8,  4 * 26(sp)\n"
        "sw s9,  4 * 27(sp)\n"
        "sw s10, 4 * 28(sp)\n"
        "sw s11, 4 * 29(sp)\n"

        // sscratch は後に別用途で使うので，元の sp をスタックに保存する
        "csrr a0, sscratch\n"
        "sw a0, 4 * 30(sp)\n"

        // カーネルスタックを設定し直す
        "addi a0, sp, 4 * 31\n"
        "csrw sscratch, a0\n"

        // a0 レジスタに，trap_frame 構造体(ここでは，上の行で保存しておいた各レジスタの状態)の先頭アドレスを代入して，handle_trap 関数を呼び出す
        "mv a0, sp\n"
        "call handle_trap\n"

        "lw ra,  4 * 0(sp)\n"
        "lw gp,  4 * 1(sp)\n"
        "lw tp,  4 * 2(sp)\n"
        "lw t0,  4 * 3(sp)\n"
        "lw t1,  4 * 4(sp)\n"
        "lw t2,  4 * 5(sp)\n"
        "lw t3,  4 * 6(sp)\n"
        "lw t4,  4 * 7(sp)\n"
        "lw t5,  4 * 8(sp)\n"
        "lw t6,  4 * 9(sp)\n"
        "lw a0,  4 * 10(sp)\n"
        "lw a1,  4 * 11(sp)\n"
        "lw a2,  4 * 12(sp)\n"
        "lw a3,  4 * 13(sp)\n"
        "lw a4,  4 * 14(sp)\n"
        "lw a5,  4 * 15(sp)\n"
        "lw a6,  4 * 16(sp)\n"
        "lw a7,  4 * 17(sp)\n"
        "lw s0,  4 * 18(sp)\n"
        "lw s1,  4 * 19(sp)\n"
        "lw s2,  4 * 20(sp)\n"
        "lw s3,  4 * 21(sp)\n"
        "lw s4,  4 * 22(sp)\n"
        "lw s5,  4 * 23(sp)\n"
        "lw s6,  4 * 24(sp)\n"
        "lw s7,  4 * 25(sp)\n"
        "lw s8,  4 * 26(sp)\n"
        "lw s9,  4 * 27(sp)\n"
        "lw s10, 4 * 28(sp)\n"
        "lw s11, 4 * 29(sp)\n"
        "lw sp,  4 * 30(sp)\n"
        "sret\n"
    );
}

void handle_trap(struct trap_frame *f) {
    // READ_CSR()マクロに引数を渡す時，引数は文字列として展開される．例えば，READ_CSR(scause) と書くと，マクロの中で #reg として "scause" という文字列が展開される
    uint32_t scause = READ_CSR(scause);
    uint32_t stval = READ_CSR(stval);
    uint32_t user_pc = READ_CSR(sepc);
    uint32_t sstatus = READ_CSR(sstatus);

    // scause レジスタに，例外の種類が格納される
    if (scause == SCAUSE_ECALL) {
        handle_syscall(f);
        user_pc += 4;
    } else if (scause == SCAUSE_STI) {
        handle_sti();
        printf("handle_trap: SCAUSE_STI handled\n");
    } else if (scause == SCAUSE_SEI) {
        handle_sei();
    } else {
        PANIC("unexpected trap scause=%x, stval=%x, sepc=%x\n", scause, stval, user_pc);
    }

    WRITE_CSR(sepc, user_pc);
    WRITE_CSR(sstatus, sstatus);
}

void handle_sei() {
    plic_handle_irq();
}

void handle_sti() {
    // タイマ割込みが発生した場合，処理をして，mtimecmp レジスタを更新
    //uint32_t mtimecmp = READ_CSR(mtimecmp);
    set_next_timer_interrupt();
    yield();
}

void handle_syscall(struct trap_frame *f) {
    switch (f->a3) {
        case SYS_WAITPID:
            int pid = f->a0;
            if (procs[pid - 1].state == PROC_EXITED) {
                procs[pid - 1].state = PROC_UNUSED;
                f->a0 = 0;
            }else {
                yield();
                f->a0 = -1;
            }
            break;
        case SYS_SPAWN:
            struct process* invader_proc = create_process(_binary_invader_bin_start, (size_t) _binary_invader_bin_size);
            f->a0 = invader_proc->pid;
            break;
        case SYS_EXIT:
            printf("process %d exited\n", current_proc->pid);
            current_proc->state = PROC_EXITED;
            free_proc_pages(current_proc);
            yield();
            PANIC("unreachable"); // exit したプロセスはここには来ない(はず)が，メモリ上には展開されたまま
        case SYS_GETCHAR:
            f->a0 = getchar();
            break;
        case SYS_PUTCHAR:
            putchar(f->a0);
            break;
        case SYS_READFILE:
        case SYS_WRITEFILE: {
            const char *filename = (const char *) f->a0;
            char *buf = (char *) f->a1;
            int len = f->a2;
            struct file *file = fs_lookup(filename);
            if (!file) {
                printf("file not found: %s\n", filename);
                f->a0 = -1;
                break;
            }

            if (len > (int) sizeof(file->data))
                len = file->size;

            if (f->a3 == SYS_WRITEFILE) {
                memcpy(file->data, buf, len);
                file->size = len;
                fs_flush();
            } else {
                memcpy(buf, file->data, len);
            }

            f->a0 = len;
            break;
        }
        case SYS_GETTIME:
            f->a0 = get_time_ms();
            break;
        default:
            PANIC("unexpected syscall a3=%x\n", f->a3);
    }
}
