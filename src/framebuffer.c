#include "framebuffer.h"

#include <stdio.h>
#include <stdlib.h>

static int is_inside(const Framebuffer *framebuffer, int x, int y)
{
    return framebuffer != NULL && framebuffer->cells != NULL &&
           x >= 0 && x < framebuffer->width &&
           y >= 0 && y < framebuffer->height;
}

static int ansi_foreground(Color color)
{
    if (color == COLOR_DEFAULT) {
        return 39;
    }
    if (color >= COLOR_BRIGHT_BLACK) {
        return 90 + ((int)color - (int)COLOR_BRIGHT_BLACK);
    }
    return 30 + (int)color;
}

static int ansi_background(Color color)
{
    if (color == COLOR_DEFAULT) {
        return 49;
    }
    if (color >= COLOR_BRIGHT_BLACK) {
        return 100 + ((int)color - (int)COLOR_BRIGHT_BLACK);
    }
    return 40 + (int)color;
}

// メモリを確保する
int framebuffer_init(Framebuffer *framebuffer, int width, int height)
{
    size_t cell_count;

    if (framebuffer == NULL || width <= 0 || height <= 0) {
        return -1;
    }

    framebuffer->width = 0;
    framebuffer->height = 0;
    framebuffer->cells = NULL;

    cell_count = (size_t)width * (size_t)height;
    framebuffer->cells = calloc(cell_count, sizeof(*framebuffer->cells));
    if (framebuffer->cells == NULL) {
        return -1;
    }

    framebuffer->width = width;
    framebuffer->height = height;
    framebuffer_clear(framebuffer, ' ', COLOR_DEFAULT, COLOR_DEFAULT);
    return 0;
}

// メモリを解放する
void framebuffer_destroy(Framebuffer *framebuffer)
{
    if (framebuffer == NULL) {
        return;
    }

    free(framebuffer->cells);
    framebuffer->cells = NULL;
    framebuffer->width = 0;
    framebuffer->height = 0;
}

// 全画面を初期化する
void framebuffer_clear(Framebuffer *framebuffer, char character,
                       Color foreground, Color background)
{
    int x;
    int y;

    if (framebuffer == NULL || framebuffer->cells == NULL) {
        return;
    }

    for (y = 0; y < framebuffer->height; y++) {
        for (x = 0; x < framebuffer->width; x++) {
            framebuffer_put(framebuffer, x, y, character, foreground, background);
        }
    }
}

// 1マスに文字を配置する
void framebuffer_put(Framebuffer *framebuffer, int x, int y, char character,
                     Color foreground, Color background)
{
    size_t index;

    if (!is_inside(framebuffer, x, y)) {
        return;
    }

    index = (size_t)y * (size_t)framebuffer->width + (size_t)x;
    framebuffer->cells[index].character = character;
    framebuffer->cells[index].foreground = foreground;
    framebuffer->cells[index].background = background;
}

// 長方形を描く
void framebuffer_fill_rect(Framebuffer *framebuffer, int x, int y,
                           int width, int height, char character,
                           Color foreground, Color background)
{
    int row;
    int column;

    if (framebuffer == NULL || width <= 0 || height <= 0) {
        return;
    }

    for (row = y; row < y + height; row++) {
        for (column = x; column < x + width; column++) {
            framebuffer_put(framebuffer, column, row, character,
                             foreground, background);
        }
    }
}

// 文字列を描く
void framebuffer_draw_text(Framebuffer *framebuffer, int x, int y,
                           const char *text, Color foreground, Color background)
{
    int column = x;

    if (text == NULL) {
        return;
    }

    while (*text != '\0') {
        if (*text == '\n') {
            break;
        }
        framebuffer_put(framebuffer, column, y, *text, foreground, background);
        column++;
        text++;
    }
}

// 実際に画面へ表示する
void framebuffer_render(const Framebuffer *framebuffer)
{
    int x;
    int y;
    Color previous_foreground = COLOR_DEFAULT;
    Color previous_background = COLOR_DEFAULT;
    int color_is_set = 0;

    if (framebuffer == NULL || framebuffer->cells == NULL) {
        return;
    }

    /* Move the terminal cursor to the top-left without clearing the screen. */
    (void)fputs("\x1b[H", stdout);

    for (y = 0; y < framebuffer->height; y++) {
        for (x = 0; x < framebuffer->width; x++) {
            size_t index = (size_t)y * (size_t)framebuffer->width + (size_t)x;
            const Cell *cell = &framebuffer->cells[index];

            if (!color_is_set || cell->foreground != previous_foreground ||
                cell->background != previous_background) {
                (void)printf("\x1b[%d;%dm",
                             ansi_foreground(cell->foreground),
                             ansi_background(cell->background));
                previous_foreground = cell->foreground;
                previous_background = cell->background;
                color_is_set = 1;
            }

            (void)putchar(cell->character);
        }

        (void)fputs("\x1b[0m", stdout);
        if (y + 1 < framebuffer->height) {
            (void)putchar('\n');
        }
        color_is_set = 0;
    }

    (void)fflush(stdout);
}
