#pragma once
#include "common.h"

// プロトタイプ宣言
__attribute__((noreturn)) void exit(void);
void waitpid(int pid);
int spawn();
void putchar(char ch);
uint32_t get_time();
int try_getchar(void);
int getchar(void);
int syscall(int sysno, int arg0, int arg1, int arg2);
int readfile(const char *filename, char *buf, int len);
int writefile(const char *filename, const char *buf, int len);
