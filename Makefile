CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra
LDLIBS = -lglut -lGLU -lGL -lm
interstellar: main.c
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)
.PHONY: clean
clean:
	rm -f interstellar
