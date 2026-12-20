#include "invader.h"

void initialize_game(Game *game_ptr){
    game_ptr->player.coord.x = 10;
    clean_back_buffer(&game_ptr->back);

    initialize_player(&game_ptr->player);
    initialize_enemy(&game_ptr->enemies);
    // 弾の初期化
    game_ptr->state = GAME_STATE_PLAYING;
    set_border(&game_ptr->back);
    draw(game_ptr);
}

void initialize_player(Player *player){
    player->coord.x = PLAYER_INITIAL_X;
    player->coord.y = PLAYER_INITIAL_Y;
    player->shooting = false;
    player->symbol = PLAYER_SYMBOL;
}

void initialize_enemy(EnemyGroup *enemies){
    enemies->coord.x = ENEMY_INITIAL_X;
    enemies->coord.y = ENEMY_INITIAL_Y;
    enemies->width = ENEMY_WIDTH;
    enemies->height = ENEMY_HEIGHT;
    enemies->symbol = ENEMY_SYMBOL;
    enemies->x_direction = DIRECTION_RIGHT;
    for (int y = 0; y < ENEMY_HEIGHT; y++) {
        for (int x = 0; x < ENEMY_WIDTH; x++) {
            enemies->alive[y][x] = true;
        }
    }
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
    for (int height = 0; height < ENEMY_HEIGHT; height++) {
        for (int width = 0; width < ENEMY_WIDTH; width++) {
            if (!enemies->alive[height][width]) {
                continue;
            }

            int x = enemies->coord.x + width;
            int y = enemies->coord.y + height;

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

    // TODO: スコア，操作方法の描画
}

int max_int(int a, int b) {
    return (a > b) ? a : b;
}

int min_int(int a, int b) {
    return (a < b) ? a : b;
}

// EnemyGroup 構造体の(x,y)を更新
void update_enemygroup_position(EnemyGroup *enemies)
{
    int right = enemies->coord.x + enemies->width - 1;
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
            default:
                break;
        }
    }

    // 条件付きで行う状態更新
    // ゲーム状態の更新
    update_game_state(game_ptr);
}

void update_game_state(Game *game_ptr){
    if (game_over(game_ptr)) {
        game_ptr->state = GAME_STATE_GAME_OVER;
        return;
    }
    // TODO: ゲームクリアの場合の分岐も入れる
}

// いずれかの敵のy座標がプレイヤのy座標と一致したらゲームオーバ
bool game_over(Game *game_ptr){
    EnemyGroup *group = &game_ptr->enemies;

    for (int height = 0; height < ENEMY_HEIGHT; height++) {
        int enemy_y = group->coord.y + height;

        if (enemy_y != game_ptr->player.coord.y) {
            continue;
        }

        for (int width = 0; width < ENEMY_WIDTH; width++) {
            if (group->alive[height][width]) {
                return true;
            }
        }
    }

    return false;
}

// すべての敵が撃破されていればゲームクリア
bool game_clear(Game *game_ptr){
    EnemyGroup *group = &game_ptr->enemies;

    for (int height = 0; height < ENEMY_HEIGHT; height++) {
        for (int width = 0; width < ENEMY_WIDTH; width++) {
            if (group->alive[height][width]) {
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
int initialize_input(void)
{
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
void finalize_input(void)
{
    if (tcsetattr(STDIN_FILENO, TCSANOW, &original_termios) == -1) {
        perror("tcsetattr");
    }
}

Input get_input(void)
{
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
            printf("GAME CLEAR!!\n"); // TODO: スコアも出す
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
