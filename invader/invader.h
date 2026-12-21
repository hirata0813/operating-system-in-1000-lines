#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int x;
    int y;
} Coord;

#define PLAYER_SYMBOL 'A'
#define ENEMY_SYMBOL 'M'
#define BULLET_SYMBOL '|'

typedef struct {
    Coord coord;
    char symbol;
} Player;

typedef enum {
    DIRECTION_LEFT = -1,
    DIRECTION_RIGHT = 1,
} X_Direction;

typedef struct {
    Coord coord;
    bool exist;
    char symbol;
} Bullet;

// 描画領域
#define WIDTH  41 // 横(x軸)
#define HEIGHT 20 // 縦(y軸)

// 敵グループの領域
// 実際に敵が何匹ずつ並んでいるか
#define ENEMY_COL  3 // 横(x軸)
#define ENEMY_ROW  3 // 縦(y軸)

// 敵同士の間隔
#define ENEMY_INTERVAL_X 1
#define ENEMY_INTERVAL_Y 2

// 敵グループの縦横領域
#define ENEMY_WIDTH \
    ((ENEMY_COL - 1) * ENEMY_INTERVAL_X + 1)

#define ENEMY_HEIGHT \
    ((ENEMY_ROW - 1) * ENEMY_INTERVAL_Y + 1)
typedef struct {
    char buffer[HEIGHT][WIDTH];
} Buffer;

typedef enum {
    GAME_STATE_PLAYING,
    GAME_STATE_GAME_OVER,
    GAME_STATE_QUIT, // ユーザによる終了操作
    GAME_STATE_CLEARED,
} GameState;

// 複数の敵が規則的な配置を保ったまま一緒に移動するため，個別の Enemy 構造体は作らない
typedef struct {
    Coord coord;
    int col; // 敵の横方向の配置数
    int row; // 敵の縦方向の配置数
    char symbol;
    X_Direction x_direction;
    bool alive[ENEMY_ROW][ENEMY_COL];
} EnemyGroup;

typedef struct {
    Player player;
    EnemyGroup enemies;
    Bullet bullet;
    Buffer front;
    Buffer back;
    GameState state;
    int score;
} Game;

// そのループ内でのキー入力に関する情報をまとめた構造体
typedef struct {
    bool has_input;
    char key;
} Input;

// プレイヤ，敵の初期位置
#define PLAYER_INITIAL_X (WIDTH / 2)
#define PLAYER_INITIAL_Y (HEIGHT - 2)
#define ENEMY_INITIAL_X (WIDTH / 2)
#define ENEMY_INITIAL_Y (1)

// フレームレート(fps)
#define FRAME_RATE 20 // FRAME_TIME_MS の計算式的に，1000 より大きな値はセットできない(FRAME_TIME_MS が切り捨てにより0になるから)
#define FRAME_TIME_MS (1000 / FRAME_RATE)

// スコア
#define SCORE_PER_ENEMY 100

// プロトタイプ宣言
void initialize_game(Game *game_ptr);
void update(Game *game_ptr, Input *input);
void update_game_state(Game *game_ptr);
void update_enemygroup_position(EnemyGroup *enemies);
void shot_bullet(Game *game_ptr);
void update_bullet_position(Game *game_ptr);
bool has_bullet_hit(Game *game_ptr, int *hit_row, int *hit_col);
bool is_bullet_in_enemy_area(Game *game_ptr);
bool is_bullet_on_enemy_position(Game *game_ptr);
bool has_bullet_reached_top(Game *game_ptr);
void draw(Game *game_ptr);
void write_to_back_buffer(Game *game_ptr);
void set_player(Buffer *back, Player *player);
void set_enemy(Buffer *back, EnemyGroup *enemies);
void set_bullet(Buffer *back, Bullet *bullet);
void set_border(Buffer *back);
void clean_back_buffer(Buffer *back);
void set_back_buffer_char(Buffer *back, int x, int y, char c);
void copy_back_to_front(Buffer *front, Buffer *back);
void output_front_buffer(Buffer *front);
void initialize_player(Player *player);
void initialize_enemy(EnemyGroup *enemies);
void initialize_bullet(Bullet *bullet);
int max_int(int a, int b);
int min_int(int a, int b);
bool game_over(Game *game_ptr);
bool game_clear(Game *game_ptr);
void print_ending_message(Game *game_ptr);
void print_other_message(Game *game_ptr);


extern int plat_init(void);
extern void plat_shutdown(void);
extern int plat_poll_key(void);
extern void plat_wait_until(uint32_t t_ms);
extern uint32_t plat_get_time();
extern void plat_draw(Game *game_ptr);
extern void plat_print_ending_message(Game *game_ptr);
extern void plat_print_other_message(Game *game_ptr);
extern void plat_clear_screen();
