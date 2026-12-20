#include <stdbool.h>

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

typedef struct {
    Coord coord;
    bool alive;
    char symbol;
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

// 初期化用
#define PLAYER_INITIAL_X (WIDTH / 2)
#define PLAYER_INITIAL_Y (HEIGHT - 2)
#define ENEMY_INITIAL_X (WIDTH / 2)
#define ENEMY_INITIAL_Y (1)

// プロトタイプ宣言
void initialize(Game *game_ptr);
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
