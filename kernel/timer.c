#include "kernel.h"
#include "common.h"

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

#define TICKS_PER_MS (CPU_FREQ / 1000)   // 10000

static uint32_t last_ticks;   // 前回読んだ time(下位32bit)
static uint32_t ticks_rem;    // ms に満たない端数
static uint32_t ms_total;     // 積算した ms

// システム起動時からの経過時間を ms 単位で返す
uint32_t get_time_ms(void) {
    uint32_t now = READ_CSR(time);
    uint32_t delta = now - last_ticks;     // ラップしても正しい差分
    last_ticks = now;

    ms_total += delta / TICKS_PER_MS;
    ticks_rem += delta % TICKS_PER_MS;
    if (ticks_rem >= TICKS_PER_MS) {
        ticks_rem -= TICKS_PER_MS;
        ms_total++;
    }
    return ms_total;
}
