# 変数を定義している  名前 := 中身 使うときは $(名前)
CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g
LDLIBS :=
# Load Libraries
TARGET := mallocraft
SOURCES := src/main.c src/terminal.c src/framebuffer.c
OBJECTS := $(SOURCES:.c=.o)

.PHONY: all clean run # 偽物宣言

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $@ $(LDLIBS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET)
