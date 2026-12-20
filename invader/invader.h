#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <termios.h>
#include <unistd.h>

typedef struct {
    int x;
    int y;
} Coord;

#define PLAYER_SYMBOL 'A'
#define ENEMY_SYMBOL 'M'
#define BULLET_SYMBOL '|'

typedef struct {
    Coord coord;
    bool shooting;
    char symbol;
} Player;

typedef enum {
    DIRECTION_LEFT,
    DIRECTION_RIGHT,
} Direction;

typedef struct {
    Coord coord;
    bool alive;
    char symbol;
    Direction direction; // TODO: 個々の敵でなく，敵グループ全体を管理する構造体のメンバとする
} Enemy;

typedef struct {
    Coord coord;
    bool exist;
    char symbol;
} Bullet;

#define WIDTH  41
#define HEIGHT 20

typedef struct {
    char buffer[HEIGHT][WIDTH];
} Buffer;

typedef enum {
    GAME_STATE_PLAYING,
    GAME_STATE_GAME_OVER,
    GAME_STATE_QUIT, // ユーザによる終了操作
    GAME_STATE_CLEARED,
} GameState;

typedef struct {
    Player player;
    Enemy enemy; // TODO: 複数の敵に拡張
    Bullet bullet;
    Buffer front;
    Buffer back;
    GameState state;
} Game;

// そのループ内でのキー入力に関する情報をまとめた構造体
typedef struct {
    bool has_input;
    char key;
} Input;

// 初期化用
#define PLAYER_INITIAL_X (WIDTH / 2)
#define PLAYER_INITIAL_Y (HEIGHT - 2)
#define ENEMY_INITIAL_X (WIDTH / 2)
#define ENEMY_INITIAL_Y (1)

// フレームレート(fps)
#define FRAME_RATE 10 // FRAME_TIME_MS の計算式的に，1000 より大きな値はセットできない(FRAME_TIME_MS が切り捨てにより0になるから)
#define FRAME_TIME_NS (1000000000 / FRAME_RATE)

// プロトタイプ宣言
void initialize_game(Game *game_ptr);
void update(Game *game_ptr, Input *input);
void update_game_state(Game *game_ptr);
void draw(Game *game_ptr);
void write_to_back_buffer(Game *game_ptr);
void set_player(Buffer *back, Player *player);
void set_enemy(Buffer *back, Enemy *enemy);
void set_bullet(Buffer *back, Bullet *bullet);
void set_border(Buffer *back);
void clean_back_buffer(Buffer *back);
void set_back_buffer_char(Buffer *back, int x, int y, char c);
void copy_back_to_front(Buffer *front, Buffer *back);
void output_front_buffer(Buffer *front);
void initialize_player(Player *player);
void initialize_enemy(Enemy *enemy);
long get_elapsed_time_ns(const struct timespec *start, const struct timespec *now);
void wait_for_next_frame(const struct timespec *start);
int max_int(int a, int b);
int min_int(int a, int b);
bool game_over(Game *game_ptr);
bool game_clear(Game *game_ptr);
void print_ending_message(Game *game_ptr);
