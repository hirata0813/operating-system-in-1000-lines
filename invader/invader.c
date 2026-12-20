#include "invader.h"
#include <string.h>
#include <stdio.h>

void initialize(Game *game_ptr){
    game_ptr->player.coord.x = 10;
    memset(game_ptr->back.buffer, ' ', sizeof(game_ptr->back.buffer));
    set_border(&game_ptr->back);
}

// バックバッファへのポインタと座標と書き込みたい文字を引数に取り，バックバッファの1要素を更新
void set_back_buffer_char(Buffer *back, int x, int y, char c) {
    if (x < 0 || x >= WIDTH ||
        y < 0 || y >= HEIGHT) {
        return;
    }

    back->buffer[y][x] = c;
}


// バックバッファを準備する
void write_to_back_buffer(Buffer *back){
    // プレイヤのセット
    // 敵のセット
    // 弾のセット
    set_border(back);
}

// バックバッファのうち，外枠を担う要素に#をセット
void set_border(Buffer *back){
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (x == 0 || x == WIDTH - 1 ||
                y == 0 || y == HEIGHT - 1) {
                set_back_buffer_char(back, x, y, '#');
            }
        }
    }
}

// バックバッファの中身をフロントバッファへコピー
void copy_back_to_front(Buffer *back, Buffer *front){
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            front->buffer[y][x] = back->buffer[y][x];
        }
    }

}

// フロントバッファの中身を出力
void output_front_buffer(Buffer *front){
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            putchar(front->buffer[y][x]);
        }
        putchar('\n');
    }
    fflush(stdout);
}

void draw(Game *game_ptr){

    // 画面全体を消してから，カーソルを左上に戻す（clearコマンドと同じ動き）
    printf ("\033[2J\033[H");

    copy_back_to_front(&game_ptr->back, &game_ptr->front);
    output_front_buffer(&game_ptr->front);

    // スコア，操作方法の描画
}

int main(void){
    Game game;
    initialize(&game);
    draw(&game);
    return 0;
}
