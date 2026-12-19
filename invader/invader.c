#include "invader.h"
#include <string.h>
#include <stdio.h>

void initialize(Game *game_ptr){
    game_ptr->player.coord.x = 10;
    memset(game_ptr->screen.buffer, '#', sizeof(game_ptr->screen.buffer));
}

// 表示用バッファを引数に取り，実際の出力処理を担当
// TODO: 描画用バッファを引数に取るようにシグネチャ，および内部処理を対応させる
void draw_screen(const Buffer *screen){
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            putchar(screen->buffer[y][x]);
        }
        putchar('\n');
    }

    fflush(stdout);
}

void draw(const Game *game_ptr){

    // 画面の左上にカーソルを移動
    printf("\033[H");

    draw_screen(&game_ptr->screen);
}

int main(void){
    Game game;
    initialize(&game);
    draw(&game);
    return 0;
}
