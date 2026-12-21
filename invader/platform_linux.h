#include "invader.h"
#include <stdint.h>
#include <time.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>

int plat_init(void);
void plat_shutdown(void);
int plat_poll_key(void);
void plat_wait_until(uint32_t t_ms);
uint32_t plat_get_time();
void plat_draw(Game *game_ptr);
void plat_print_ending_message(Game *game_ptr);
void plat_print_other_message(Game *game_ptr);
