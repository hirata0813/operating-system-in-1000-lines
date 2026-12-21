#include "invader.h"
#include <stdio.h>

void initialize_game(Game *game_ptr){
    game_ptr->player.coord.x = 10;
    clean_back_buffer(&game_ptr->back);

    initialize_player(&game_ptr->player);
    initialize_enemy(&game_ptr->enemies);
    initialize_bullet(&game_ptr->bullet);
    game_ptr->state = GAME_STATE_PLAYING;
    game_ptr->score = 0;
    set_border(&game_ptr->back);
    draw(game_ptr);
}

void initialize_player(Player *player){
    player->coord.x = PLAYER_INITIAL_X;
    player->coord.y = PLAYER_INITIAL_Y;
    player->symbol = PLAYER_SYMBOL;
}

void initialize_enemy(EnemyGroup *enemies){
    enemies->coord.x = ENEMY_INITIAL_X;
    enemies->coord.y = ENEMY_INITIAL_Y;
    enemies->col = ENEMY_COL;
    enemies->row = ENEMY_ROW;
    enemies->symbol = ENEMY_SYMBOL;
    enemies->x_direction = DIRECTION_RIGHT;
    for (int y = 0; y < enemies->row; y++) {
        for (int x = 0; x < enemies->col; x++) {
            enemies->alive[y][x] = true;
        }
    }
}

void initialize_bullet(Bullet *bullet){
    bullet->coord.x = 0;
    bullet->coord.y = 0;
    bullet->exist = false;
    bullet->symbol = BULLET_SYMBOL;
}

// バックバッファへのポインタと座標と書き込みたい文字を引数に取り，バックバッファの1要素を更新
void set_back_buffer_char(Buffer *back, int x, int y, char c) {
    if (x < 0 || x >= WIDTH ||
        y < 0 || y >= HEIGHT) {
        return;
    }

    back->buffer[y][x] = c;
}

// バックバッファの全要素を' '(空白)にする
void clean_back_buffer(Buffer *back){
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            back->buffer[y][x] = ' ';
        }
    }
}

// バックバッファを準備する
void write_to_back_buffer(Game *game_ptr)
{
    clean_back_buffer(&game_ptr->back);
    set_player(&game_ptr->back, &game_ptr->player);
    set_enemy(&game_ptr->back, &game_ptr->enemies);

    if (game_ptr->bullet.exist) {
        set_bullet(&game_ptr->back, &game_ptr->bullet);
    }

    set_border(&game_ptr->back);
}

// バックバッファにプレイヤ要素をセット
void set_player(Buffer *back, Player *player){
    set_back_buffer_char(back, player->coord.x, player->coord.y, player->symbol);
}

// バックバッファに敵要素をセット
void set_enemy(Buffer *back, EnemyGroup *enemies){
    for (int row = 0; row < enemies->row; row++) {
        for (int col = 0; col < enemies->col; col++) {
            if (!enemies->alive[row][col]) {
                continue;
            }

            int x = enemies->coord.x + col * ENEMY_INTERVAL_X;
            int y = enemies->coord.y + row * ENEMY_INTERVAL_Y;

            set_back_buffer_char(back, x, y, enemies->symbol);
        }
    }
}

// バックバッファに弾要素をセット
void set_bullet(Buffer *back, Bullet *bullet){
    set_back_buffer_char(back, bullet->coord.x, bullet->coord.y, bullet->symbol);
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

    write_to_back_buffer(game_ptr);
    copy_back_to_front(&game_ptr->back, &game_ptr->front);
    output_front_buffer(&game_ptr->front);
    print_other_message(game_ptr);
}

void print_other_message(Game *game_ptr){
    printf("a/d: Move | q: Quit | space: Shot | Score: %d\n", game_ptr->score);
}

int max_int(int a, int b) {
    return (a > b) ? a : b;
}

int min_int(int a, int b) {
    return (a < b) ? a : b;
}

// EnemyGroup 構造体の(x,y)を更新
void update_enemygroup_position(EnemyGroup *enemies){
    int right = enemies->coord.x + ENEMY_WIDTH - 1;
    int left = enemies->coord.x;

    if ((enemies->x_direction == DIRECTION_RIGHT && right >= WIDTH - 2) ||
        (enemies->x_direction == DIRECTION_LEFT && left <= 1)) {
        // 進行方向の端に到達した場合
        enemies->coord.y++;
        enemies->x_direction *= -1;
    } else {
        enemies->coord.x += enemies->x_direction;
    }
}

void update(Game *game_ptr, Input *input){
    // 常に行う状態更新
    update_enemygroup_position(&game_ptr->enemies);
    bool shot_this_frame = false;
    // キー入力に対する状態更新
    if (input->has_input) {
        switch (input->key) {
            case 'a':
                game_ptr->player.coord.x = max_int(game_ptr->player.coord.x - 1, 1);
                break;
            case 'd':
                game_ptr->player.coord.x = min_int(game_ptr->player.coord.x + 1, WIDTH - 2);
                break;
            case 'q':
                game_ptr->state = GAME_STATE_QUIT;
                break;
            case ' ':
                if (!game_ptr->bullet.exist) {
                    shot_bullet(game_ptr);
                    shot_this_frame = true;
                }
                break;
            default:
                break;
        }
    }

    // 条件付きで行う状態更新
    if (game_ptr->bullet.exist && !shot_this_frame) { // 弾が存在し，かつこのフレームでspaceが入力されていない
        update_bullet_position(game_ptr);
    }

    int hit_row;
    int hit_col;
    if (game_ptr->bullet.exist && has_bullet_hit(game_ptr, &hit_row, &hit_col)) {
        game_ptr->enemies.alive[hit_row][hit_col] = false;
        game_ptr->bullet.exist = false;
        game_ptr->score += SCORE_PER_ENEMY;
    }

    if (game_ptr->bullet.exist && has_bullet_reached_top(game_ptr)) {
        game_ptr->bullet.exist = false;
    }

    // ゲーム状態の更新
    update_game_state(game_ptr);
}

// 弾をプレイヤの真上に用意(座標の初期化)
void shot_bullet(Game *game_ptr){
    game_ptr->bullet.coord.x = game_ptr->player.coord.x;
    game_ptr->bullet.coord.y = game_ptr->player.coord.y - 1;
    game_ptr->bullet.exist = true;
}

// 弾が敵の領域内に存在するか判定
bool is_bullet_in_enemy_area(Game *game_ptr){
    int left = game_ptr->enemies.coord.x;
    int right = left + ENEMY_WIDTH - 1;
    int top = game_ptr->enemies.coord.y;
    int bottom = top + ENEMY_HEIGHT - 1;

    return left <= game_ptr->bullet.coord.x && game_ptr->bullet.coord.x <= right &&
           top <= game_ptr->bullet.coord.y && game_ptr->bullet.coord.y <= bottom;
}

// 弾の座標に敵が配置されているか判定
bool is_bullet_on_enemy_position(Game *game_ptr){
    int dx = game_ptr->bullet.coord.x - game_ptr->enemies.coord.x;
    int dy = game_ptr->bullet.coord.y - game_ptr->enemies.coord.y;

    return dx % ENEMY_INTERVAL_X == 0 && dy % ENEMY_INTERVAL_Y == 0;
}

// 現在の弾の座標と一致する敵がいるか確認
bool has_bullet_hit(Game *game_ptr, int *hit_row, int *hit_col){
    if (!is_bullet_in_enemy_area(game_ptr)) {
        return false;
    }

    if (!is_bullet_on_enemy_position(game_ptr)) {
        return false;
    }

    // 弾と一致する敵の座標を，敵の位置情報(何行目何列目か)に変換
    int col = (game_ptr->bullet.coord.x - game_ptr->enemies.coord.x) / ENEMY_INTERVAL_X;
    int row = (game_ptr->bullet.coord.y - game_ptr->enemies.coord.y) / ENEMY_INTERVAL_Y;

    if (!game_ptr->enemies.alive[row][col]) {
        return false;
    }

    *hit_row = row;
    *hit_col = col;

    return true;
}

// 弾を上に動かす
void update_bullet_position(Game *game_ptr){
    game_ptr->bullet.coord.y--;
}

bool has_bullet_reached_top(Game *game_ptr){
    return game_ptr->bullet.coord.y < 1;
}

void update_game_state(Game *game_ptr){
    if (game_over(game_ptr)) {
        game_ptr->state = GAME_STATE_GAME_OVER;
    }else if (game_clear(game_ptr)) {
        game_ptr->state = GAME_STATE_CLEARED;
    }
    return;
}

// いずれかの敵のy座標がプレイヤのy座標と一致したらゲームオーバ
bool game_over(Game *game){
    EnemyGroup *enemies = &game->enemies;

    for (int row = 0; row < enemies->row; row++) {
        int enemy_y = enemies->coord.y + row * ENEMY_INTERVAL_Y;

        if (enemy_y != game->player.coord.y) {
            continue;
        }

        for (int col = 0; col < enemies->col; col++) {
            if (enemies->alive[row][col]) {
                return true;
            }
        }
    }

    return false;
}

// すべての敵が撃破されていればゲームクリア
bool game_clear(Game *game_ptr){
    EnemyGroup *enemies = &game_ptr->enemies;

    for (int row = 0; row < enemies->row; row++) {
        for (int col = 0; col < enemies->col; col++) {
            if (enemies->alive[row][col]) {
                return false;
            }
        }
    }

    return true;
}

long get_elapsed_time_ns(const struct timespec *start, const struct timespec *now) {
    return (now->tv_sec - start->tv_sec) * 1000000000L
         + (now->tv_nsec - start->tv_nsec);
}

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
int initialize_input(void){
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
void finalize_input(void){
    if (tcsetattr(STDIN_FILENO, TCSANOW, &original_termios) == -1) {
        perror("tcsetattr");
    }
}

Input get_input(void){
    Input input = {0};

    ssize_t n = read(STDIN_FILENO, &input.key, 1);

    if (n == 1) {
        input.has_input = true;
    }

    return input;
}

void print_ending_message(Game *game_ptr){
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

int main(void){
    Game game;
    struct timespec start;
    Input input;

    initialize_input();
    initialize_game(&game);
    while (game.state == GAME_STATE_PLAYING) {
        clock_gettime(CLOCK_MONOTONIC, &start);
        // キー入力の待機
        input = get_input();

        // 状態更新
        update(&game, &input);

        if (game.state == GAME_STATE_QUIT) {
            break;
        }
        // 描画
        draw(&game);
 
        wait_for_next_frame(&start);
    }

    print_ending_message(&game);
    finalize_input();
    return 0;
}
