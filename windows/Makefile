# Makefile for LCD Simulator

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra 
LDFLAGS = -L./lib -lmingw32 -lSDL2main -lSDL2

# Source files (can be extended with SRCS += path)
SRCS = main.c \
	lcd_simulator.c \
	../DIP/DIP_core/DIP.c \
	../DIP/DIP_core/DIP_utils.c \
	../DIP/DIP_core/DIP_algorithms.c \
	../DIP/DIP_platform/generic/generic_algo.c
	
OBJS = $(addprefix build/,$(notdir $(SRCS:.c=.o)))

# Include paths (can be extended with INCLUDES += -Ipath)
INCLUDES = -I. \
	-I../DIP/DIP_platform/generic \
	-I../DIP/DIP_include \
	-Iwindows 
	
	
	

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

build/%.o: ../DIP/DIP_core/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

build/%.o: ../DIP/DIP_platform/generic/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@


clean:
	rm -f $(TARGET)
	rm -f build/*.o

.PHONY: all clean