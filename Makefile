CC := gcc
CFLAGS := -Wall -Wextra -Wpedantic -std=c11 -ggdb -I./third-party/raylib-5.5_linux_amd64/include
LDFLAGS := -L./third-party/raylib-5.5_linux_amd64/lib -lraylib -lm -Wl,--rpath=./third-party/raylib-5.5_linux_amd64/lib

rings.exe: src/main.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	$(RM) -f rings.exe
