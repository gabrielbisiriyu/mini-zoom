CC = gcc
CFLAGS = -Wall -pthread
INCLUDES = -Iinclude
BUILD = build

all: $(BUILD) server client voice_udp

$(BUILD):
	mkdir -p $(BUILD)

server: src/server.c
	$(CC) $(CFLAGS) $(INCLUDES) -o $(BUILD)/server src/server.c

client: src/client.c
	$(CC) $(CFLAGS) $(INCLUDES) -o $(BUILD)/client src/client.c

voice_udp: src/voice_udp.c
	$(CC) $(CFLAGS) -o $(BUILD)/voice_udp src/voice_udp.c

clean:
	rm -rf $(BUILD)/*
