# Makefile for Windows GDI Arena Game

CC = gcc
CFLAGS = -Wall -O2
LDFLAGS = -lgdi32 -lmsimg32 -mwindows

TARGET = arena_game.exe
SOURCE = main_gui.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET) $(LDFLAGS)

clean:
	del /f $(TARGET)

run: $(TARGET)
	$(TARGET)

.PHONY: all clean run
