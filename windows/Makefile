# Makefile for LCD Simulator

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra 
LDFLAGS = -L./lib -lmingw32 -lSDL2main -lSDL2

# Source files (can be extended with SRCS += path)
SRCS = main.c \
	lcd_simulator.c \
	../DIP/DIP_include/DIP.c \
	../DIP/DIP_core/utils/DIP_utils.c \
	../DIP/DIP_core/algorithms/DIP_convert.c \
	../DIP/DIP_core/algorithms/DIP_filter.c \
	../DIP/DIP_platform/generic/generic_convert.c \
	../DIP/DIP_platform/generic/generic_filter.c
	
OBJS = $(addprefix build/,$(notdir $(SRCS:.c=.o)))

# Include paths (can be extended with INCLUDES += -Ipath)
INCLUDES = -I. \
	-I../DIP \
	-I../DIP/DIP_include \
	-I../DIP/DIP_core/utils \
	-I../DIP/DIP_core \
	-I../DIP/DIP_platform/generic \
	-Iwindows \
	-I../DIP/DIP_core/algorithms \
	-I../DIP/DIP_core/utils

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

build/%.o: ../DIP/DIP_core/algorithms/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@



build/%.o: ../DIP/DIP_platform/generic/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

build/%.o: ../DIP/DIP_include/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

build/%.o: ../DIP/DIP_core/utils/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(TARGET)
	rm -f build/*.o

.PHONY: all clean