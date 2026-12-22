#include "platform.h"
#include "user.h"

// 次のフレーム処理までの待ち(ポーリングで待機)
// 引数に渡した時刻に達するまで待ち続ける
void plat_wait_until(uint32_t t_ms){
    while ((plat_get_time() < t_ms)) {}
}

// 現在時刻をmsオーダで返す
uint32_t plat_get_time(void){
    return get_time();
}

// 端末を即時入力モードにする(1000行OSでは不要)
int plat_init(void){
    return 0;
}

// 元の端末設定に戻す(1000行OSでは不要)
void plat_shutdown(void){
    return;
}

// 入力された1文字 or -1 を返す
// 即返る
int plat_poll_key(void){
    return try_getchar();
}

void plat_clear_screen(){
    // 画面全体を消してから，カーソルを左上に戻す（clearコマンドと同じ動き）
    printf ("\033[2J\033[H");
}

// Game 構造体を受け取り，フロントバッファの中身を画面へ表示する
void plat_draw(Game *game_ptr){
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            putchar(game_ptr->front.buffer[y][x]);
        }
        putchar('\n');
    }
}

// Game 構造体のポインタを受け取り，操作方法やスコアを表示する
void plat_print_other_message(Game *game_ptr){
    printf("a/d: Move | q: Quit | space: Shot | Score: %d\n", game_ptr->score);
}

// Game 構造体のポインタを受け取り，ゲーム終了時のメッセージを表示する
void plat_print_ending_message(Game *game_ptr){
    switch (game_ptr->state) {
        case GAME_STATE_GAME_OVER: 
            printf("GAME OVER!!\n");
            break;
        case GAME_STATE_CLEARED:
            printf("GAME CLEAR!!\n");
            break;
        case GAME_STATE_QUIT:
            printf("Quit invader.\n");
            break;
        default:
            break;
    }
}
