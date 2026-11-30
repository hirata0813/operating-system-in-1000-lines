#include "kernel.h"
#include "common.h"

typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef uint32_t size_t;

#define SIE_STIE   (1 << 5)  // sie レジスタの Supervisor Timer Interrupt Enable ビット
#define SSTATUS_SIE (1 << 1) // sstatus レジスタの Supervisor Interrupt Enable ビット

void enable_timer_interrupt() {
    // 割り込みを有効化するための設定
    // 1. sstatus レジスタの SIE ビットをセットして，S-Mode での割り込みを有効化
    uint32_t sstatus = READ_CSR(sstatus);
    WRITE_CSR(sstatus, sstatus | SSTATUS_SIE);

    // 2. sie レジスタの STIE ビットをセットして，S-Mode でタイマ割り込みを処理するようにする
    uint32_t sie = READ_CSR(sie);
    WRITE_CSR(sie, sie | SIE_STIE);
}

void print_sstatus_reg() {
    uint32_t sstatus = READ_CSR(sstatus);
    printf("sstatus reg: %x\n", sstatus);
}

void set_next_timer_interrupt() {
    // time レジスタの値を取得
    uint32_t timeh = READ_CSR(timeh);
    uint32_t time  = READ_CSR(time);
    uint64_t now = ((uint64_t)timeh << 32) | time;

    // 64bitのまま加算(オーバーフローしてもtimeh側へ正しく繰り上がる)
    uint64_t next = now + STI_INTERVAL;

    // mtimecmp レジスタの値を time レジスタの値 + STI_INTERVAL に設定
    // 64bit値を下位/上位に分けてSBIへ渡す
    sbi_call((long)(next & 0xffffffff),   // a0: 下位32bit
             (long)(next >> 32),          // a1: 上位32bit
             0, 0, 0, 0,
             0,           // fid = 0
             0x54494d45);               // eid = 0x54494d45
}

void print_current_time(){
    // time レジスタと timeh レジスタを読み，現在のハードウェアタイマを確認
    uint32_t timeh = READ_CSR(timeh);
    uint32_t time = READ_CSR(time);
    printf("timeh: %x, time: %x\n", timeh, time);
    printf("Total Cycle: %x%x\n", timeh, time);          // 64bit値を16進16桁で表示
    uint32_t seconds = (uint32_t)(time / CPU_FREQ);  // RV32 で64bit演算しようとすると，error: undefined symbol: __udivdi3 が発生する．timeh は，システム起動後429sまでは0なので，一旦 timeh は0として扱う
    printf("Total Time (sec): %d\n", seconds);
}

