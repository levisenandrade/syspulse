CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Wconversion
CPPFLAGS = -Iinclude -D_POSIX_C_SOURCE=200809L -MMD -MP

TARGET = syspulse
LDLIBS = -lncurses

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
DEP = $(OBJ:.o=.d)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDLIBS)

src/%.o: src/%.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJ) $(DEP) $(TARGET)

-include $(DEP)
