CC      := gcc
CFLAGS  := -O2 -Wall -Wextra -std=c11 -pedantic
LDFLAGS := -lm
TARGET  := gtrain
SRC     := src/main.c
PREFIX  := $(HOME)/.local/bin

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

install: $(TARGET)
	install -Dm755 $(TARGET) $(PREFIX)/$(TARGET)

uninstall:
	rm -f $(PREFIX)/$(TARGET)

clean:
	rm -f $(TARGET)
