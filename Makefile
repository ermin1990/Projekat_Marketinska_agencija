CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -pedantic
IZVORI = $(wildcard src/*.c)
ZAGLAVLJA = $(wildcard src/*.h)

agencija: $(IZVORI) $(ZAGLAVLJA)
	$(CC) $(CFLAGS) $(IZVORI) -o agencija

.PHONY: pokreni ocisti

pokreni: agencija
	./agencija

ocisti:
	rm -f agencija agencija.exe
