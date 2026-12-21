#include "platform_linux.h"

// 次のフレーム処理までの時間調整(ポーリングで待機)
void wait_for_next_frame(const struct timespec *start){
    struct timespec now;
    long elapsed_ns;

    while (1) {
        clock_gettime(CLOCK_MONOTONIC, &now);
        elapsed_ns = get_elapsed_time_ns(start, &now);

        if (elapsed_ns >= FRAME_TIME_NS) {
            break;
        }
    }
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
