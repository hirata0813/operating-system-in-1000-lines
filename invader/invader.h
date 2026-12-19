#include <stdbool.h>

typedef struct {
    int x;
    int y;
} Coord;

typedef struct {
    Coord coord;
    bool shooting;
    char symbol;
} Player;

typedef struct {
    Coord coord;
    bool exist;
    char symbol;
} Enemy;

typedef struct {
    Coord coord;
    bool exist;
    char symbol;
} Bullet;

#define WIDTH  40
#define HEIGHT 20

typedef struct {
    char buffer[HEIGHT][WIDTH];
} Buffer;

typedef struct {
    Player player;
    Enemy enemy; // TODO: 複数の敵に拡張
    Bullet bullet;
    Buffer screen;
} Game;

// プロトタイプ宣言
void initialize(Game *game_ptr);
void draw(const Game *game_ptr);
