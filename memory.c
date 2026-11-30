#include "kernel.h"
#include "common.h"

typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef uint32_t size_t;

// ページテーブルの所有プロセスを管理する配列
struct process *page_owners[TOTAL_PAGES];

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

