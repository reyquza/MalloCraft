# ターミナルをゲーム用にする
#define _POSIX_C_SOURCE 200809L

#include "terminal.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

int terminal_init(Terminal *terminal)
{
    struct termios raw;
    static const char enter_screen[] =
        "\x1b[?1049h"  /* alternate screen */
        "\x1b[?25l"    /* hide cursor */
        "\x1b[2J"      /* clear screen */
        "\x1b[H";      /* cursor to top-left */

    if (terminal == NULL) {
        return -1;
    }

    memset(terminal, 0, sizeof(*terminal));

    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "MalloCraft must be run in an interactive terminal.\n");
        return -1;
    }

    if (tcgetattr(STDIN_FILENO, &terminal->original_settings) == -1) {
        perror("tcgetattr");
        return -1;
    }
    terminal->settings_saved = 1;

    raw = terminal->original_settings;
    raw.c_iflag &= (tcflag_t)~(IXON | ICRNL);
    raw.c_lflag &= (tcflag_t)~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        perror("tcsetattr");
        terminal->settings_saved = 0;
        return -1;
    }

    if (write(STDOUT_FILENO, enter_screen, sizeof(enter_screen) - 1) == -1) {
        perror("write");
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &terminal->original_settings);
        terminal->settings_saved = 0;
        return -1;
    }

    terminal->active = 1;
    return 0;
}

void terminal_shutdown(Terminal *terminal)
{
    static const char leave_screen[] =
        "\x1b[0m"      /* reset colors */
        "\x1b[?25h"    /* show cursor */
        "\x1b[?1049l"; /* return to normal screen */

    if (terminal == NULL) {
        return;
    }

    if (terminal->active) {
        (void)write(STDOUT_FILENO, leave_screen, sizeof(leave_screen) - 1);
        terminal->active = 0;
    }

    if (terminal->settings_saved) {
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &terminal->original_settings);
        terminal->settings_saved = 0;
    }
}

int terminal_poll_key(int timeout_ms)
{
    struct pollfd descriptor;
    unsigned char byte;
    int result;

    descriptor.fd = STDIN_FILENO;
    descriptor.events = POLLIN;
    descriptor.revents = 0;

    do {
        result = poll(&descriptor, 1, timeout_ms);
    } while (result == -1 && errno == EINTR);

    if (result <= 0 || (descriptor.revents & POLLIN) == 0) {
        return -1;
    }

    if (read(STDIN_FILENO, &byte, 1) != 1) {
        return -1;
    }

    return (int)byte;
}

int terminal_get_size(int *columns, int *rows)
{
    struct winsize size;

    if (columns == NULL || rows == NULL) {
        return -1;
    }

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == -1 ||
        size.ws_col == 0 || size.ws_row == 0) {
        return -1;
    }

    *columns = (int)size.ws_col;
    *rows = (int)size.ws_row;
    return 0;
}
