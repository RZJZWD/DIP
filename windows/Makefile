# Makefile for LCD Simulator

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra 
LDFLAGS = -L./lib -lmingw32 -lSDL2main -lSDL2

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = -L./lib -lmingw32 -lSDL2main -lSDL2

# Source files (can be extended with SRCS += path)
SRCS = main.c lcd_simulator.c ../DIP/DIP_util.c ../DIP/DIP.c
OBJS = $(addprefix build/,$(notdir $(SRCS:.c=.o)))

# Include paths (can be extended with INCLUDES += -Ipath)
INCLUDES = -I../DIP -I.

# Target executable
TARGET = lcd_simulator.exe

# Ensure build directory exists
$(shell mkdir -p build)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $^ $(LDFLAGS)

build/%.o: ../DIP/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

build/%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	powershell -Command "rm -Recurse -Force build"
	rm lcd_simulator.exe

.PHONY: all clean