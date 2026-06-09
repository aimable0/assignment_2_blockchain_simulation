# Makefile – Blockchain Formative 2

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -Wno-deprecated-declarations
LDFLAGS = -lssl -lcrypto
TARGET  = attendance_chain
SRCS    = main.c blockchain.c crypto.c registry.c persistence.c ledger.c mining.c
OBJS    = $(SRCS:.c=.o)
DEPS    = blockchain.h

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c $(DEPS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

reset: clean
	rm -f private_key.pem public_key.pem attendance_chain.dat

re: clean all