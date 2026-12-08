#ifndef MALLOCRAFT_TERMINAL_H
#define MALLOCRAFT_TERMINAL_H

#include <termios.h>

typedef struct {
    struct termios original_settings;
    int settings_saved;
    int active;
} Terminal;

/* Enter a raw, alternate-screen terminal mode. Returns 0 on success. */
int terminal_init(Terminal *terminal);

/* Restore the user's terminal settings and normal screen. Safe to call twice. */
void terminal_shutdown(Terminal *terminal);

/* Return one input byte if available, or -1 if no input arrived before timeout_ms. */
int terminal_poll_key(int timeout_ms);

/* Read terminal dimensions. Returns 0 on success, -1 if unavailable. */
int terminal_get_size(int *columns, int *rows);

#endif
