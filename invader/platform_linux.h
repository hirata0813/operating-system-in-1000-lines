#include <stdint.h>
#include <time.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>

int plat_init(void);
int plat_init(void);
void plat_shutdown(void);
int plat_poll_key(void);
void plat_wait_until(uint32_t t_ms);
uint32_t plat_get_time();
