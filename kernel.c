#include "kernel.h"
#include "common.h"

typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef uint32_t size_t;

extern char __bss[], __bss_end[], __stack_top[]; // リンカスクリプトで定義されているシンボル
extern char _binary_shell_bin_start[], _binary_shell_bin_size[]; // shell.bin.o に入っているシンボル

// ページテーブルの所有プロセスを管理する配列
struct process *page_owners[TOTAL_PAGES];

// disk[]: ディスクイメージをそのまま展開するための変数
// files[]: disk[] の中身を構造化して区切った配列
struct file files[FILES_MAX];
uint8_t disk[DISK_MAX_SIZE];

// virtio デバイスの MMIO 上レジスタを操作する関数群
uint32_t virtio_reg_read32(unsigned offset) {
    return *((volatile uint32_t *) (VIRTIO_BLK_PADDR + offset));
}

uint64_t virtio_reg_read64(unsigned offset) {
    return *((volatile uint64_t *) (VIRTIO_BLK_PADDR + offset));
}

void virtio_reg_write32(unsigned offset, uint32_t value) {
    *((volatile uint32_t *) (VIRTIO_BLK_PADDR + offset)) = value;
}

void virtio_reg_fetch_and_or32(unsigned offset, uint32_t value) {
    virtio_reg_write32(offset, virtio_reg_read32(offset) | value);
}

// files[](disk[] の中身をファイルごとのエントリに区切った配列) を順番に走査し，ファイル名が一致するエントリを探す
struct file *fs_lookup(const char *filename) {
    for (int i = 0; i < FILES_MAX; i++) {
        struct file *file = &files[i];
        if (!strcmp(file->name, filename))
            return file;
    }

    return NULL;
}

// n ページ分のメモリを動的に割り当て，その先頭アドレスを返す
// この関数は，ページ単位でメモリを割り当てる．1ページは 4096 バイト

// カーネルのグローバル変数
struct free_page {
    struct free_page *next;
};

// フリーリストの先頭を指すポインタ
static struct free_page *free_list = NULL;
// free_list の中身は，フリーリストの第1要素があるアドレスで，free_list自体のアドレスもグローバルに利用できるので，どこからでもフリーリストを利用できる
// free_list 自体は，リストの1要素ではなくただのポインタ変数(間違えやすいので注意)
// free_list -> next ( (*free_list).next の糖衣構文) は，第二要素のアドレス(つまり，第一要素が持つ next メンバ)を表す
// つまり，free_list == NULL は，フリーリストが空であることを意味し，free_list -> next == NULL は，フリーリストに1つしか要素がないことを意味する

void dump_free_list(void) {
    printf("free_list dump:\n");
    if (free_list == NULL) {
        printf("  (empty)\n");
        return;
    }
    struct free_page *cur = free_list;
    int index = 0;
    while (cur != NULL) {
        printf("  [%d] addr: %x, next: %x\n",
               index,
               (uint32_t) cur,
               (uint32_t) cur->next);
        cur = cur->next;
        index++;
    }
    printf("\n");
}

// 動的割当用ページ(__free_ram 〜 __free_ram_end 内のページ)について，そのページのインデックスを返す
// 主に，alloc_pages 内で，動的に割り当てたページのインデックスを計算し，page_owners[] に所有者情報を登録するために使う
// PPN とは異なる．PPN は，アドレス空間全体をページ単位で分割したときの番号だが，この関数で返すのは，__free_ram 〜 __free_ram_end の範囲内でのページ番号
uint32_t paddr_to_index(paddr_t paddr) {
    if (paddr < (paddr_t)__free_ram || paddr >= (paddr_t)__free_ram_end){ // 無効な物理アドレスの場合
        return -1;
    }
    //printf("paddr_to_index: paddr %x, index %d\n", paddr, (paddr - (paddr_t)__free_ram) / PAGE_SIZE);
    
    return (paddr - (paddr_t)__free_ram) / PAGE_SIZE;
}

// n ページ連続確保（n=1 の単ページ確保を基本とする）
paddr_t alloc_pages(struct process* proc, uint32_t n) {
    static paddr_t next_paddr = (paddr_t) __free_ram; // 未使用領域の先頭アドレスを指す変数．関数呼び出し間で値が保持される
    // 単ページならフリーリストから取得を試みる
    if (n == 1 && free_list != NULL) {
        //printf("Starting free list allocation:\n");
        struct free_page *page = free_list; // フリーリストの先頭1要素をページとして割り当てる
        free_list = free_list->next; // それまで第二要素だったものをフリーリストの先頭にする

        uint32_t page_index = paddr_to_index((paddr_t) page);
        if (page_index == (uint32_t)-1) {
            PANIC("alloc_pages: invalid page address %x\n", (paddr_t) page);
        }
        page_owners[page_index] = proc; // ページの所有者を登録
        memset((void *) page, 0, PAGE_SIZE);
        //printf("  > allocated page address: %x\n", (uint32_t) page);
        //printf("  > next_paddr: %x\n", next_paddr);
        //dump_free_list();
        //printf("alloc_pages: paddr %x allocated\n", (paddr_t) page);
        return (paddr_t) page;
    }

    // フリーリストにない場合はバンプアロケータで確保
    // printf("Starting n = %d bump allocation:\n", n);
    // printf("  > prev next_paddr: %x\n", next_paddr);
    paddr_t paddr = next_paddr;
    next_paddr += n * PAGE_SIZE;
    if (next_paddr > (paddr_t) __free_ram_end)
        PANIC("out of memory");
    // printf("  > next next_paddr: %x\n", next_paddr);
    // printf("\n");

    // n ページ分すべてに所有者情報を登録
    for (uint32_t i = 0; i < n; i++) {
        uint32_t page_index = paddr_to_index(paddr + i * PAGE_SIZE);
        if (page_index == (uint32_t)-1)
            PANIC("alloc_pages: invalid page address %x\n", paddr + i * PAGE_SIZE);
        page_owners[page_index] = proc;
    }

    memset((void *) paddr, 0, n * PAGE_SIZE);

    //printf("alloc_pages: paddr %x allocated\n", paddr);
    return paddr;
}

// n ページ解放（ページの中身にポインタを書き込んでリストへ）
void free_pages(paddr_t paddr, uint32_t n) {
    // 1ページずつフリーリストに追加していく
    // printf("Starting n = %d freeing pages\n", n);
    // printf("\n");
    for (uint32_t i = 0; i < n; i++) {
        // printf("  > freeing page address: %x, i = %d\n", paddr, i);
        paddr_t p = paddr + i * PAGE_SIZE; // ページの先頭アドレスを計算
        struct free_page *page = (struct free_page *) p; // ページの先頭アドレスを，free_page* 型として無理やり解釈
                                                         // ここでキャストしているのは，そのようにすると，next メンバへのアクセスが可能になるから
                                                         // 構造体ポインタ型は，構造体の実体そのものではないため，構造体が持つメンバへのアクセスはできないように思える
                                                         // しかし，構造体ポインタ型にすることで，そのアドレスから始まる領域を「メモリレイアウトが構造体の実体通りになっていると解釈しろ」とできる
                                                         // 構造体は，メンバの並び順に従い連続してデータが置かれたメモリ配置となっている
                                                         // そのため，各メンバは，ベースアドレス+オフセットでアクセスできる
                                                         // この下にある page->next も，ベースアドレス+オフセット(この場合，メンバがnextだけなのでベースアドレスそのもの)の位置には next メンバがあると解釈し，まるで構造体メンバにアクセスするかのように書ける
        page->next = free_list; // page というアドレスから始まる4096バイトのページのうち，先頭4バイト(つまり，next メンバ領域)に free_list の値(つまり，それまでの先頭要素)を格納
        free_list = page; // free_list の値を page に更新し，page をフリーリストの先頭にする．このようにすることで，page がフリーリストの先頭に割り込む形で登録される
        // dump_free_list();
    }
}

void delay(void) {
    for (int i = 0; i < 30000000; i++)
        __asm__ __volatile__("nop"); // 何もしない命令
}

// 1段目のページテーブル(table1)，マップしたい仮想アドレス(vaddr)，マップ先の物理アドレス(paddr)，ページテーブルエントリに設定するフラグ(flags)を受け取り，ページテーブルを構築する
// vaddr と paddr の対応を1エントリ登録する
// table1[vpn1] は，第2レベルテーブルのPPN(物理メモリ全体を4KBで区切ったときに，何番目のページになるか)と，第2レベルテーブルが作成されているかどうかを表すビット(0bit目)が入っている．
void map_page(struct process* proc, uint32_t *table1, uint32_t vaddr, paddr_t paddr, uint32_t flags) {
    // ページサイズが 4KB なので，vaddr，paddr ともに 4KB 単位である必要がある
    if (!is_aligned(vaddr, PAGE_SIZE))
        PANIC("unaligned vaddr %x", vaddr);

    if (!is_aligned(paddr, PAGE_SIZE))
        PANIC("unaligned paddr %x", paddr);

    // まず，第2レベルテーブルという空の入れ物を用意して，table1[vpn1] からそこへの道案内を登録
    uint32_t vpn1 = (vaddr >> 22) & 0x3ff;
    if ((table1[vpn1] & PAGE_V) == 0) { // table1[vpn1]の0bit目を見て，第2レベルテーブルが存在するか確認
        uint32_t pt_paddr = alloc_pages(proc, 1);
        table1[vpn1] = ((pt_paddr / PAGE_SIZE) << 10) | PAGE_V; // 10bit 目以降に PPN をセットして，フラグを立てる
    }

    // 次に，第2レベルテーブルに，中身(仮想->物理の対応エントリ)を追加
    uint32_t vpn0 = (vaddr >> 12) & 0x3ff; // vaddr の 12～21bitを取り出す
    uint32_t *table0 = (uint32_t *) ((table1[vpn1] >> 10) * PAGE_SIZE); // table1[vpn1]から PPN を取り出して，第2レベルテーブルの先頭アドレスに変換する
    table0[vpn0] = ((paddr / PAGE_SIZE) << 10) | flags | PAGE_V; // table0[vpn0]の10bit目以降に PPN をセット，下位10bitにフラグを詰め込む

    // 中盤のPPNと最後のPPNは意味が異なる．中盤の方は，第2レベルテーブルを指すページ番号で，最後の方は，物理アドレスに変換するためのPPN
}

struct virtio_virtq *blk_request_vq;
struct virtio_blk_req *blk_req;
paddr_t blk_req_paddr;
uint64_t blk_capacity;

void virtio_blk_init(void) {
    if (virtio_reg_read32(VIRTIO_REG_MAGIC) != 0x74726976)
        PANIC("virtio: invalid magic value");
    if (virtio_reg_read32(VIRTIO_REG_VERSION) != 1)
        PANIC("virtio: invalid version");
    if (virtio_reg_read32(VIRTIO_REG_DEVICE_ID) != VIRTIO_DEVICE_BLK)
        PANIC("virtio: invalid device id");

    // 1. デバイスをリセット
    virtio_reg_write32(VIRTIO_REG_DEVICE_STATUS, 0);
    // 2. ACKNOWLEDGEステータスビットを設定: デバイスを認識した
    virtio_reg_fetch_and_or32(VIRTIO_REG_DEVICE_STATUS, VIRTIO_STATUS_ACK);
    // 3. DRIVERステータスビットを設定: デバイスの使い方を知っている
    virtio_reg_fetch_and_or32(VIRTIO_REG_DEVICE_STATUS, VIRTIO_STATUS_DRIVER);
    // ページサイズを設定: 4KBページを使用。PFN (ページフレーム番号) の計算に使われる
    virtio_reg_write32(VIRTIO_REG_PAGE_SIZE, PAGE_SIZE);
    // ディスク読み書き用のキューを初期化
    blk_request_vq = virtq_init(0);
    // 6. DRIVER_OKステータスビットを設定: デバイスが使用可能になった
    virtio_reg_write32(VIRTIO_REG_DEVICE_STATUS, VIRTIO_STATUS_DRIVER_OK);

    // ディスクの容量を取得
    blk_capacity = virtio_reg_read64(VIRTIO_REG_DEVICE_CONFIG + 0) * SECTOR_SIZE;
    printf("virtio-blk: capacity is %d bytes\n", (int)blk_capacity);

    // デバイスへの処理要求を格納する領域を確保
    blk_req_paddr = alloc_pages(NULL, align_up(sizeof(*blk_req), PAGE_SIZE) / PAGE_SIZE);
    blk_req = (struct virtio_blk_req *) blk_req_paddr;
}

struct virtio_virtq *virtq_init(unsigned index) {
    paddr_t virtq_paddr = alloc_pages(NULL, align_up(sizeof(struct virtio_virtq), PAGE_SIZE) / PAGE_SIZE);
    struct virtio_virtq *vq = (struct virtio_virtq *) virtq_paddr;
    vq->queue_index = index;
    vq->used_index = (volatile uint16_t *) &vq->used.index;
    // キューを選択: virtqueueのインデックスを書き込む (最初のキューは0)
    virtio_reg_write32(VIRTIO_REG_QUEUE_SEL, index);
    // キューサイズを指定: 使用するディスクリプタの数を書き込む
    virtio_reg_write32(VIRTIO_REG_QUEUE_NUM, VIRTQ_ENTRY_NUM);
    // キューのページフレーム番号 (物理アドレスではない!) を書き込む
    virtio_reg_write32(VIRTIO_REG_QUEUE_PFN, virtq_paddr / PAGE_SIZE);
    return vq;
}

// デバイスに新しいリクエストがあることを通知する。desc_indexは、新しいリクエストの
// 先頭ディスクリプタのインデックス。
void virtq_kick(struct virtio_virtq *vq, int desc_index) {
    vq->avail.ring[vq->avail.index % VIRTQ_ENTRY_NUM] = desc_index;
    vq->avail.index++;
    __sync_synchronize();
    virtio_reg_write32(VIRTIO_REG_QUEUE_NOTIFY, vq->queue_index);
    vq->last_used_index++;
}

// デバイスが処理中のリクエストがあるかどうかを返す。
bool virtq_is_busy(struct virtio_virtq *vq) {
    return vq->last_used_index != *vq->used_index;
}

// virtio-blkデバイスの読み書き。
// OS 側は，この関数だけ知っておけば良く，他の関数の内部実装は気にしなくて良い
// 第一引数：読み込みの場合はデータの受取先，書き込みの場合はデータの送り元
// 第二引数：読み書きするセクタ番号
// 第三引数：読み込みなら0，書き込みなら1
void read_write_disk(void *buf, unsigned sector, int is_write) {
    if (sector >= blk_capacity / SECTOR_SIZE) {
        printf("virtio: tried to read/write sector=%d, but capacity is %d\n",
              sector, blk_capacity / SECTOR_SIZE);
        return;
    }

    // virtio-blkの仕様に従って、リクエストを構築する
    blk_req->sector = sector;
    blk_req->type = is_write ? VIRTIO_BLK_T_OUT : VIRTIO_BLK_T_IN;
    if (is_write)
        memcpy(blk_req->data, buf, SECTOR_SIZE);

    // virtqueueのディスクリプタを構築する (3つのディスクリプタを使う)
    struct virtio_virtq *vq = blk_request_vq;
    vq->descs[0].addr = blk_req_paddr;
    vq->descs[0].len = sizeof(uint32_t) * 2 + sizeof(uint64_t);
    vq->descs[0].flags = VIRTQ_DESC_F_NEXT;
    vq->descs[0].next = 1;

    vq->descs[1].addr = blk_req_paddr + offsetof(struct virtio_blk_req, data);
    vq->descs[1].len = SECTOR_SIZE;
    vq->descs[1].flags = VIRTQ_DESC_F_NEXT | (is_write ? 0 : VIRTQ_DESC_F_WRITE);
    vq->descs[1].next = 2;

    vq->descs[2].addr = blk_req_paddr + offsetof(struct virtio_blk_req, status);
    vq->descs[2].len = sizeof(uint8_t);
    vq->descs[2].flags = VIRTQ_DESC_F_WRITE;

    // デバイスに新しいリクエストがあることを通知する
    virtq_kick(vq, 0);

    // デバイス側の処理が終わるまで待つ
    while (virtq_is_busy(vq))
        ;

    // virtio-blk: 0でない値が返ってきたらエラー
    if (blk_req->status != 0) {
        printf("virtio: warn: failed to read/write sector=%d status=%d\n",
               sector, blk_req->status);
        return;
    }

    // 読み込み処理の場合は、バッファにデータをコピーする
    if (!is_write)
        memcpy(buf, blk_req->data, SECTOR_SIZE);
}

int oct2int(char *oct, int len) {
    int dec = 0;
    for (int i = 0; i < len; i++) {
        if (oct[i] < '0' || oct[i] > '7')
            break;

        dec = dec * 8 + (oct[i] - '0');
    }
    return dec;
}

void fs_init(void) {
    // ディスク(disk.tar)の中身を丸ごとメモリに読み込む
    for (unsigned sector = 0; sector < sizeof(disk) / SECTOR_SIZE; sector++)
        read_write_disk(&disk[sector * SECTOR_SIZE], sector, false);

    // tar ファイルの中身(ヘッダ->データ->ヘッダ->データ->...)を順番に解析し，files構造体へコピーする
    unsigned off = 0;
    for (int i = 0; i < FILES_MAX; i++) {
        struct tar_header *header = (struct tar_header *) &disk[off];
        if (header->name[0] == '\0')
            break;

        if (strcmp(header->magic, "ustar") != 0)
            PANIC("invalid tar header: magic=\"%s\"", header->magic);

        int filesz = oct2int(header->size, sizeof(header->size));
        struct file *file = &files[i];
        file->in_use = true;
        strcpy(file->name, header->name);
        memcpy(file->data, header->data, filesz);
        file->size = filesz;
        printf("file: %s, size=%d\n", file->name, file->size);

        off += align_up(sizeof(struct tar_header) + filesz, SECTOR_SIZE);
    }
}

void fs_flush(void) {
    // files変数の各ファイルの内容をdisk変数に書き込む
    memset(disk, 0, sizeof(disk));
    unsigned off = 0;
    for (int file_i = 0; file_i < FILES_MAX; file_i++) {
        struct file *file = &files[file_i];
        if (!file->in_use)
            continue;

        struct tar_header *header = (struct tar_header *) &disk[off];
        memset(header, 0, sizeof(*header));
        strcpy(header->name, file->name);
        strcpy(header->mode, "000644");
        strcpy(header->magic, "ustar");
        strcpy(header->version, "00");
        header->type = '0';

        // ファイルサイズを8進数文字列に変換
        int filesz = file->size;
        for (int i = sizeof(header->size); i > 0; i--) {
            header->size[i - 1] = (filesz % 8) + '0';
            filesz /= 8;
        }

        // チェックサムを計算
        int checksum = ' ' * sizeof(header->checksum);
        for (unsigned i = 0; i < sizeof(struct tar_header); i++)
            checksum += (unsigned char) disk[off + i];

        for (int i = 5; i >= 0; i--) {
            header->checksum[i] = (checksum % 8) + '0';
            checksum /= 8;
        }

        // ファイルデータをコピー
        memcpy(header->data, file->data, file->size);
        off += align_up(sizeof(struct tar_header) + file->size, SECTOR_SIZE);
    }

    // disk変数の内容をディスクに書き込む
    for (unsigned sector = 0; sector < sizeof(disk) / SECTOR_SIZE; sector++)
        read_write_disk(&disk[sector * SECTOR_SIZE], sector, true);

    printf("wrote %d bytes to disk\n", sizeof(disk));
}

void page_owners_init(void) {
    for (int i = 0; i < TOTAL_PAGES; i++)
        page_owners[i] = PAGE_UNALLOCATED;
}

void print_page_owner(int page_index) {
    if (page_index < 0 || page_index >= TOTAL_PAGES) {
        printf("Invalid page index: %d\n", page_index);
        return;
    }

    paddr_t page_addr = page_index * PAGE_SIZE;
    struct process* owner = page_owners[page_index];

    if (owner == PAGE_UNALLOCATED) {
        printf("Page %d (address 0x%x) is unallocated.\n", page_index, page_addr);
    } else {
        printf("Page %d (address 0x%x) is owned by process with PID %d.\n", page_index, page_addr, owner->pid);
    }
}

void print_page_owner_by_proc(struct process *proc) {
    for (int i = 0; i < TOTAL_PAGES; i++) {
        if (page_owners[i] == proc) {
            paddr_t page_addr = (paddr_t)__free_ram + i * PAGE_SIZE; // 該当ページのエントリを計算
            if (page_owners[i] == PAGE_UNALLOCATED) {
                printf("Page %d (address 0x%x) is unallocated.\n", i + 1, page_addr);
            } else {
                printf("Page %d (address 0x%x) is owned.\n", i + 1, page_addr);
            }
        }
    }
}

int num_page(struct process *proc) {
    int num = 0;
    for (int i = 0; i < TOTAL_PAGES; i++) {
        if (page_owners[i] == proc)
            num++;
    }
    return num;
}

void free_proc_pages(struct process *proc){
    // page_owners 配列を走査し、指定されたプロセスが所有するページを解放
    for (int i = 0; i < TOTAL_PAGES; i++) {
        if (page_owners[i] == proc) {
            paddr_t page_addr = (paddr_t)__free_ram + i * PAGE_SIZE; // 該当ページのエントリを計算
            free_pages(page_addr, 1); // ページを解放
            page_owners[i] = PAGE_UNALLOCATED;
        }
    }
}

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

void kernel_main(void) {
    memset(__bss, 0, (size_t) __bss_end - (size_t) __bss);
    WRITE_CSR(stvec, (uint32_t) kernel_entry);
    printf("===== Kernel Start =====\n");
    printf("__free_ram: %x, __free_ram_end: %x\n", (paddr_t) __free_ram, (paddr_t) __free_ram_end);

    // page_owners を初期化(全ページ未割り当てという状態を作る)
    page_owners_init();

    virtio_blk_init();
    fs_init();

    // タイマ割り込みを有効化
    enable_timer_interrupt();

    // mtimecmp レジスタの値を初期化
    set_next_timer_interrupt();

    idle_proc = create_idle_process();
    idle_proc->pid = 0;

    struct process* shell_proc = create_process(_binary_shell_bin_start, (size_t) _binary_shell_bin_size);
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
