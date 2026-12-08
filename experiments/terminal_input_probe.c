#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

/*
 * MalloCraft - Milestone 01: terminal input probe
 *
 * Checks keyboard input and xterm-style mouse reporting.
 * Keys:
 *   Q : quit
 *   T : switch between all-motion (1003) and drag-only (1002) mouse modes
 */

typedef enum {
    PARSER_NORMAL,
    PARSER_ESCAPE,
    PARSER_CSI,
    PARSER_SGR_MOUSE
} ParserState;

typedef struct {
    ParserState state;
    int values[3];
    int field_index;
    int has_digits;
} InputParser;

typedef struct {
    int x;
    int y;
    int dx;
    int dy;
    int button_code;
    int has_position;
    unsigned long event_count;
    const char *event_name;
} MouseInfo;

static struct termios g_original_termios;
static int g_termios_saved = 0;
static int g_terminal_active = 0;
static volatile sig_atomic_t g_running = 1;

static void handle_signal(int signal_number)
{
    (void)signal_number;
    g_running = 0;
}

static void terminal_restore(void)
{
    if (g_terminal_active) {
        static const char restore_screen[] =
            "\x1b[?1003l"  /* stop all-motion mouse reporting */
            "\x1b[?1002l"  /* stop drag mouse reporting */
            "\x1b[?1000l"  /* stop click mouse reporting */
            "\x1b[?1006l"  /* disable SGR mouse encoding */
            "\x1b[0m"      /* reset text attributes */
            "\x1b[?25h"    /* show cursor */
            "\x1b[?1049l"; /* return to the normal screen */

        (void)write(STDOUT_FILENO, restore_screen, sizeof(restore_screen) - 1);
        g_terminal_active = 0;
    }

    if (g_termios_saved) {
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_original_termios);
        g_termios_saved = 0;
    }
}

static int terminal_initialize(void)
{
    struct termios raw;

    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "Please run this program in an interactive terminal.\n");
        return -1;
    }

    if (tcgetattr(STDIN_FILENO, &g_original_termios) == -1) {
        perror("tcgetattr");
        return -1;
    }
    g_termios_saved = 1;

    if (atexit(terminal_restore) != 0) {
        fprintf(stderr, "Could not register terminal cleanup.\n");
        return -1;
    }

    raw = g_original_termios;
    raw.c_iflag &= (tcflag_t)~(IXON | ICRNL);
    raw.c_lflag &= (tcflag_t)~(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        perror("tcsetattr");
        return -1;
    }

    static const char enter_screen[] =
        "\x1b[?1049h"  /* use alternate screen */
        "\x1b[?25l"    /* hide text cursor */
        "\x1b[2J"      /* clear screen */
        "\x1b[H"       /* move cursor to top-left */
        "\x1b[?1000h"  /* report mouse clicks/releases */
        "\x1b[?1003h"  /* also report mouse motion, if supported */
        "\x1b[?1006h"; /* use SGR mouse event format */

    if (write(STDOUT_FILENO, enter_screen, sizeof(enter_screen) - 1) == -1) {
        perror("write");
        return -1;
    }
    g_terminal_active = 1;

    return 0;
}

static const char *mouse_button_name(int code)
{
    switch (code & 3) {
        case 0: return "LEFT";
        case 1: return "MIDDLE";
        case 2: return "RIGHT";
        default: return "NONE / MOTION";
    }
}

static void reset_mouse_sequence(InputParser *parser)
{
    parser->values[0] = 0;
    parser->values[1] = 0;
    parser->values[2] = 0;
    parser->field_index = 0;
    parser->has_digits = 0;
}

static void process_mouse_event(
    InputParser *parser,
    MouseInfo *mouse,
    unsigned char terminator)
{
    int button = parser->values[0];
    int x = parser->values[1];
    int y = parser->values[2];

    mouse->dx = mouse->has_position ? x - mouse->x : 0;
    mouse->dy = mouse->has_position ? y - mouse->y : 0;
    mouse->x = x;
    mouse->y = y;
    mouse->button_code = button;
    mouse->has_position = 1;
    mouse->event_count++;

    if ((button & 32) != 0) {
        mouse->event_name = "MOVE";
    } else if (terminator == 'm') {
        mouse->event_name = "RELEASE";
    } else {
        mouse->event_name = "PRESS";
    }
}

static void process_input_byte(
    unsigned char byte,
    InputParser *parser,
    MouseInfo *mouse,
    char *last_key,
    int *mouse_mode)
{
    switch (parser->state) {
        case PARSER_NORMAL:
            if (byte == 0x1b) {
                parser->state = PARSER_ESCAPE;
            } else if (byte == 'q' || byte == 'Q') {
                g_running = 0;
            } else if (byte == 't' || byte == 'T') {
                if (*mouse_mode == 1003) {
                    static const char drag_mode[] = "\x1b[?1003l\x1b[?1000h\x1b[?1002h";
                    (void)write(STDOUT_FILENO, drag_mode, sizeof(drag_mode) - 1);
                    *mouse_mode = 1002;
                } else {
                    static const char all_motion_mode[] = "\x1b[?1002l\x1b[?1000h\x1b[?1003h";
                    (void)write(STDOUT_FILENO, all_motion_mode, sizeof(all_motion_mode) - 1);
                    *mouse_mode = 1003;
                }
                *last_key = 't';
            } else if (byte >= 32 && byte <= 126) {
                *last_key = (char)byte;
            }
            break;

        case PARSER_ESCAPE:
            if (byte == '[') {
                parser->state = PARSER_CSI;
            } else {
                parser->state = PARSER_NORMAL;
            }
            break;

        case PARSER_CSI:
            if (byte == '<') {
                reset_mouse_sequence(parser);
                parser->state = PARSER_SGR_MOUSE;
            } else if (byte >= 0x40 && byte <= 0x7e) {
                /* End of a different CSI sequence, such as an arrow key. */
                parser->state = PARSER_NORMAL;
            }
            break;

        case PARSER_SGR_MOUSE:
            if (byte >= '0' && byte <= '9') {
                parser->values[parser->field_index] =
                    parser->values[parser->field_index] * 10 + (byte - '0');
                parser->has_digits = 1;
            } else if (byte == ';' && parser->field_index < 2) {
                parser->field_index++;
                parser->has_digits = 0;
            } else if (byte == 'M' || byte == 'm') {
                if (parser->field_index == 2) {
                    process_mouse_event(parser, mouse, byte);
                }
                parser->state = PARSER_NORMAL;
            } else {
                parser->state = PARSER_NORMAL;
            }
            break;
    }
}

static void draw_status(const MouseInfo *mouse, char last_key, int mouse_mode)
{
    printf("\x1b[H");
    printf("MalloCraft - terminal input probe\n");
    printf("=================================\n\n");
    printf("Move the mouse, click left/right, and try holding a button while moving.\n");
    printf("Press T to switch mouse tracking mode. Press Q to quit.\n\n");
    printf("Mouse mode : %s\n", mouse_mode == 1003 ? "ALL MOTION (1003)" : "DRAG ONLY (1002)");
    printf("Mouse pos  : x=%d, y=%d\n", mouse->x, mouse->y);
    printf("Mouse delta: dx=%d, dy=%d\n", mouse->dx, mouse->dy);
    printf("Last event : %s / %s\n", mouse->event_name,
           mouse->has_position ? mouse_button_name(mouse->button_code) : "NO EVENT YET");
    printf("Events     : %lu\n", mouse->event_count);
    printf("Last key   : %c\n", last_key ? last_key : '-');
    printf("\nIf free movement does not register, press T and try dragging.\n");
    printf("\x1b[J");
    fflush(stdout);
}

int main(void)
{
    struct sigaction action = {0};
    InputParser parser = { .state = PARSER_NORMAL };
    MouseInfo mouse = {
        .x = 0,
        .y = 0,
        .dx = 0,
        .dy = 0,
        .button_code = 0,
        .has_position = 0,
        .event_count = 0,
        .event_name = "WAITING"
    };
    char last_key = '\0';
    int mouse_mode = 1003;

    if (terminal_initialize() == -1) {
        return EXIT_FAILURE;
    }

    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    (void)sigaction(SIGINT, &action, NULL);
    (void)sigaction(SIGTERM, &action, NULL);

    while (g_running) {
        struct pollfd input_fd = {
            .fd = STDIN_FILENO,
            .events = POLLIN,
            .revents = 0
        };
        int ready = poll(&input_fd, 1, 16);

        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            break;
        }

        if (ready > 0 && (input_fd.revents & POLLIN) != 0) {
            unsigned char buffer[128];
            ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));

            if (bytes_read > 0) {
                for (ssize_t i = 0; i < bytes_read; i++) {
                    process_input_byte(buffer[i], &parser, &mouse, &last_key, &mouse_mode);
                }
            }
        }

        draw_status(&mouse, last_key, mouse_mode);
    }

    return EXIT_SUCCESS;
}
