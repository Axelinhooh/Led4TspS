CC = /sdk/aarch64-linux-gnu/bin/aarch64-linux-gnu-gcc
SYSROOT = /sdk/usr
CFLAGS = -Wall -O2 \
    --sysroot=$(SYSROOT) \
    -I$(SYSROOT)/include \
    -I$(SYSROOT)/include/SDL2
LDFLAGS = \
    --sysroot=$(SYSROOT) \
    -L$(SYSROOT)/lib \
    -lSDL2 -lSDL2_ttf -lm

TARGET = led4tsps
SRC = main.c

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET)
