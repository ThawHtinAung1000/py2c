CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g -Iinclude
LDLIBS = -lm

SOURCES = src/main.c \
          src/token.c \
          src/lexer.c \
          src/ast.c \
          src/parser.c \
          src/type.c \
          src/symbol_table.c \
          src/semantic.c

HEADERS = $(wildcard include/*.h)

ifeq ($(OS),Windows_NT)
	TARGET = build/py2c.exe
	MKDIR = if not exist build mkdir build
	RM = if exist build rmdir /s /q build
	RUN_CMD = build\py2c.exe examples/input.py
else
	TARGET = build/py2c
	MKDIR = mkdir -p build
	RM = rm -rf build
	RUN_CMD = ./$(TARGET) examples/input.py
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(MKDIR)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDLIBS)

run: $(TARGET)
	$(RUN_CMD)

clean:
	$(RM)