#ifndef MALLOCRAFT_FRAMEBUFFER_H
#define MALLOCRAFT_FRAMEBUFFER_H

typedef enum {
    COLOR_DEFAULT = -1,
    COLOR_BLACK = 0,
    COLOR_RED,
    COLOR_GREEN,
    COLOR_YELLOW,
    COLOR_BLUE,
    COLOR_MAGENTA,
    COLOR_CYAN,
    COLOR_WHITE,
    COLOR_BRIGHT_BLACK,
    COLOR_BRIGHT_RED,
    COLOR_BRIGHT_GREEN,
    COLOR_BRIGHT_YELLOW,
    COLOR_BRIGHT_BLUE,
    COLOR_BRIGHT_MAGENTA,
    COLOR_BRIGHT_CYAN,
    COLOR_BRIGHT_WHITE
} Color;

typedef struct {
    char character;
    Color foreground;
    Color background;
} Cell;

typedef struct {
    int width;
    int height;
    Cell *cells;
} Framebuffer;

int framebuffer_init(Framebuffer *framebuffer, int width, int height);
void framebuffer_destroy(Framebuffer *framebuffer);
void framebuffer_clear(Framebuffer *framebuffer, char character,
                       Color foreground, Color background);
void framebuffer_put(Framebuffer *framebuffer, int x, int y, char character,
                     Color foreground, Color background);
void framebuffer_fill_rect(Framebuffer *framebuffer, int x, int y,
                           int width, int height, char character,
                           Color foreground, Color background);
void framebuffer_draw_text(Framebuffer *framebuffer, int x, int y,
                           const char *text, Color foreground, Color background);
void framebuffer_render(const Framebuffer *framebuffer);

#endif
