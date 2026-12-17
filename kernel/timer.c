#include "kernel.h"
#include "common.h"

#define SIE_STIE   (1 << 5)  // sie レジスタの Supervisor Timer Interrupt Enable ビット

void enable_timer_interrupt() {
    // sie レジスタの STIE ビットをセットして，S-Mode でタイマ割り込みを処理するようにする
    uint32_t sie = READ_CSR(sie);
    WRITE_CSR(sie, sie | SIE_STIE);
}

// time を 64ビットで読み出す
// timeh → time → timeh の順に読み，上位が変化していたらやり直す
static uint64_t read_time64(void) {
    uint32_t hi1, hi2, lo;
    do {
        hi1 = READ_CSR(timeh);
        lo  = READ_CSR(time);
        hi2 = READ_CSR(timeh);
    } while (hi1 != hi2);
    return ((uint64_t)hi1 << 32) | lo;
}

void set_next_timer_interrupt(void) {
    uint64_t now  = read_time64();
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
