#include "framebuffer.h"
#include "terminal.h"

#include <stdio.h>

static void draw_demo_scene(Framebuffer *framebuffer)
{
    int width = framebuffer->width;
    int height = framebuffer->height;
    int horizon = height / 2;
    int x;

    framebuffer_clear(framebuffer, ' ', COLOR_WHITE, COLOR_BLUE);

    /* A simple sky and distant blocky mountains. */
    for (x = 3; x < width - 3; x += 11) {
        framebuffer_put(framebuffer, x, horizon - 2, '/', COLOR_BRIGHT_WHITE, COLOR_BLUE);
        framebuffer_put(framebuffer, x + 1, horizon - 1, '/', COLOR_BRIGHT_WHITE, COLOR_BLUE);
        framebuffer_put(framebuffer, x + 2, horizon, '/', COLOR_BRIGHT_WHITE, COLOR_BLUE);
    }

    /* Ground layers. */
    framebuffer_fill_rect(framebuffer, 0, horizon + 1, width, 2,
                          ' ', COLOR_GREEN, COLOR_GREEN);
    framebuffer_fill_rect(framebuffer, 0, horizon + 3, width, height - horizon - 3,
                          ' ', COLOR_YELLOW, COLOR_YELLOW);

    /* A small blocky tree, drawn cell by cell. */
    framebuffer_fill_rect(framebuffer, width / 5, horizon - 3, 5, 2,
                          '#', COLOR_BRIGHT_GREEN, COLOR_BRIGHT_GREEN);
    framebuffer_fill_rect(framebuffer, width / 5 + 2, horizon - 1, 1, 2,
                          '|', COLOR_BRIGHT_YELLOW, COLOR_YELLOW);

    /* A stone block and a crystal to preview foreground/background colors. */
    framebuffer_fill_rect(framebuffer, width * 3 / 5, horizon, 5, 3,
                          '#', COLOR_BRIGHT_WHITE, COLOR_BRIGHT_BLACK);
    framebuffer_put(framebuffer, width * 3 / 5 + 2, horizon + 1,
                    '*', COLOR_BRIGHT_CYAN, COLOR_BRIGHT_BLACK);

    /* Crosshair and status panel. */
    framebuffer_put(framebuffer, width / 2, horizon - 1,
                    '+', COLOR_BRIGHT_WHITE, COLOR_BLUE);
    framebuffer_draw_text(framebuffer, 2, 1,
                          "MALLOCRAFT // FRAMEBUFFER PROTOTYPE",
                          COLOR_BRIGHT_WHITE, COLOR_BLUE);
    framebuffer_draw_text(framebuffer, 2, height - 2,
                          "WASD: not connected yet    Q: quit",
                          COLOR_BLACK, COLOR_BRIGHT_WHITE);
}

int main(void)
{
    Terminal terminal;
    Framebuffer framebuffer;
    int columns;
    int rows;
    int width;
    int height;
    int key;

    if (terminal_init(&terminal) != 0) {
        return 1;
    }

    if (terminal_get_size(&columns, &rows) != 0) {
        columns = 80;
        rows = 24;
    }

    /* Leave one terminal column/row as a safety margin against line wrapping. */
    width = columns - 1;
    height = rows - 1;
    if (width > 100) width = 100;
    if (height > 35) height = 35;

    if (width < 40 || height < 12) {
        terminal_shutdown(&terminal);
        fprintf(stderr, "Please enlarge the terminal to at least 40 columns x 12 rows.\n");
        return 1;
    }

    if (framebuffer_init(&framebuffer, width, height) != 0) {
        terminal_shutdown(&terminal);
        fprintf(stderr, "Could not allocate the framebuffer.\n");
        return 1;
    }

    draw_demo_scene(&framebuffer);
    framebuffer_render(&framebuffer);

    for (;;) {
        key = terminal_poll_key(100);
        if (key == 'q' || key == 'Q' || key == 3) {
            break;
        }
    }

    framebuffer_destroy(&framebuffer);
    terminal_shutdown(&terminal);
    return 0;
}
