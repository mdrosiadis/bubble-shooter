
CFLAGS=-Wall -Wextra -I./raylib-5.5_linux_amd64/include -L./raylib-5.5_linux_amd64/lib
LIBS=-l:libraylib.a -lm


all: shooter

run: shooter
	./shooter

shooter: shooter.c
	$(CC) -o shooter shooter.c $(CFLAGS) $(LIBS)
