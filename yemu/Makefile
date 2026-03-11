CC = gcc
CFLAGS = -Wall -O2 -Iinclude

SRC = src/main.c src/cpu.c src/memory.c
OBJ = $(SRC:.c=.o)
TARGET = yemu

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
