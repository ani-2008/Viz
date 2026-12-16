CC= gcc
CFLAGS = -Wall -Wextra -g

ifeq ($(OS),Windows_NT)
    LDFLAGS = -lmingw32 -lSDL2main -lSDL2
    TARGET = build/main.exe
else
    LDFLAGS = -lSDL2 -lm -lpthread -ldl 
    TARGET = build/main
endif

all : $(TARGET)

$(TARGET) : src/main.c include/miniaudio.h
	mkdir -p build/
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

clean:
	rm -rf build/
