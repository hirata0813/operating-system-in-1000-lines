#include "platform_linux.h"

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
