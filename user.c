#include "user.h"

extern char __stack_top[];

// システムコールラッパ
void waitpid(int pid) {
    while (syscall(SYS_WAITPID, pid, 0, 0) < 0){
    }
}

int spawn() {
    return syscall(SYS_SPAWN, 0, 0, 0);
}

uint32_t get_time() {
    return syscall(SYS_GETTIME, 0, 0, 0);
}

void putchar(char ch) {
    syscall(SYS_PUTCHAR, ch, 0, 0);
}

int getchar(void) {
    int ch;
    // 何かしらの文字が入力されるまで繰り返し getchar syscall を発行する
    while ((ch = syscall(SYS_GETCHAR, 0, 0, 0)) < 0)
        ;
    return ch;
}

// getchar の即返るバージョン(未読文字1文字 or -1)
int try_getchar(void) {
    return syscall(SYS_GETCHAR, 0, 0, 0);
}

__attribute__((noreturn)) void exit(void) {
    syscall(SYS_EXIT, 0, 0, 0);
    for (;;);
}

int readfile(const char *filename, char *buf, int len) {
    return syscall(SYS_READFILE, (int) filename, (int) buf, len);
}

int writefile(const char *filename, const char *buf, int len) {
    return syscall(SYS_WRITEFILE, (int) filename, (int) buf, len);
}

__attribute__((section(".text.start")))
__attribute__((naked))
void start(void) {
    __asm__ __volatile__(
        "mv sp, %[stack_top]\n"
        "call main\n"
        "call exit\n" ::[stack_top] "r"(__stack_top));
}

// a0~a2 にシステムコールの引数，a3 にシステムコール番号をセットして，ecall 命令を実行する
int syscall(int sysno, int arg0, int arg1, int arg2) {
    register int a0 __asm__("a0") = arg0;
    register int a1 __asm__("a1") = arg1;
    register int a2 __asm__("a2") = arg2;
    register int a3 __asm__("a3") = sysno;

    __asm__ __volatile__("ecall"
                         : "=r"(a0)
                         : "r"(a0), "r"(a1), "r"(a2), "r"(a3)
                         : "memory");

    return a0;
}
