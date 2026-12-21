#include "platform.h"
#include <termios.h>
#include <time.h>
#include <stdio.h>
#include <unistd.h>

// 次のフレーム処理までの待ち(ポーリングで待機)
// 引数に渡した時刻に達するまで待ち続ける
void plat_wait_until(uint32_t t_ms){
    while ((plat_get_time() < t_ms)) {}
}

// 現在時刻をmsオーダで返す
uint32_t plat_get_time(void){
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000u + ts.tv_nsec / 1000000u;
}

static struct termios original_termios;

// 端末を即時入力モードにする
int plat_init(void){
    struct termios new_termios;

    // 現在の端末設定を保存
    if (tcgetattr(STDIN_FILENO, &original_termios) == -1) {
        perror("tcgetattr");
        return -1;
    }

    new_termios = original_termios;

    // カノニカルモードとエコーを無効化
    new_termios.c_lflag &= ~(ICANON | ECHO);

    // 入力がなくても read() がすぐに戻るようにする
    new_termios.c_cc[VMIN] = 0;
    new_termios.c_cc[VTIME] = 0;

    // 端末設定を変更
    if (tcsetattr(STDIN_FILENO, TCSANOW, &new_termios) == -1) {
        perror("tcsetattr");
        return -1;
    }

    return 0;
}

// 元の端末設定に戻す
void plat_shutdown(void){
    if (tcsetattr(STDIN_FILENO, TCSANOW, &original_termios) == -1) {
        perror("tcsetattr");
    }
}

// 入力された1文字 or -1 を返す
// 即返る
int plat_poll_key(void){
    char key;
    ssize_t n = read(STDIN_FILENO, &key, 1);
    return (n == 1) ? key : -1;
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
    fflush(stdout);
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
