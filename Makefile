#Nica Antonio-Ionut 313CA
CC = gcc
CFLAGS = -Wall -Wextra -Werror -g
SRC = tema1.c
OUT = tema1

build: $(OUT)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) -o $(OUT) $(SRC)

run: build
	./$(OUT)

clean:
	rm -f tema1 tema2

.PHONY: build run clean