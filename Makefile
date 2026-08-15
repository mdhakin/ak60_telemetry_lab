CC := gcc
CFLAGS := -Wall -Wextra -std=c11 -D_DEFAULT_SOURCE -Iinclude
TARGET := ak60_telemetry

SRC := src/main.c \
       src/ak60_telemetry.c \
	   src/udp_telemetry.c

OBJ := $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean