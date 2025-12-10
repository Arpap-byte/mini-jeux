# Makefile pour Chicken Launcher
# Compile avec Raylib

# Détection automatique du compilateur (clang pour MSYS2 CLANG64, sinon gcc)
ifeq ($(shell which clang 2>/dev/null),)
    CC = gcc
else
    CC = clang
endif

CFLAGS = -Wall -Wextra -O2
LDFLAGS = -lraylib -lm

# Détection du système
UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Linux)
    LDFLAGS += -lGL -lpthread -ldl -lrt -lX11
endif

ifeq ($(UNAME_S),Darwin)
    LDFLAGS += -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
endif

# Windows (MinGW/MSYS2)
ifeq ($(OS),Windows_NT)
    LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
    TARGET = chicken_launcher.exe
else
    TARGET = chicken_launcher
endif

SRC = main.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)
	@echo "✓ Compilation réussie: $(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
