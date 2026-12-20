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
    Buffer front;
    Buffer back;
} Game;

// プロトタイプ宣言
void initialize(Game *game_ptr);
void draw(Game *game_ptr);
void write_to_back_buffer(Buffer *back);
void set_border(Buffer *back);
void set_back_buffer_char(Buffer *back, int x, int y, char c);
void copy_back_to_front(Buffer *front, Buffer *back);
void output_front_buffer(Buffer *front);
