CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -std=c11

LDLIBS ?=

all: fnic_rx fnic_mailbox_ctrl fnic_tx

fnic_rx: fnic_rx.c
	$(CC) $(CFLAGS) -o $@ $<

fnic_mailbox_ctrl: fnic_mailbox_ctrl.c
	$(CC) $(CFLAGS) -o $@ $<

fnic_tx: fnic_tx.c
	$(CC) $(CFLAGS) -o $@ $< -lm

clean:
	rm -f fnic_rx fnic_mailbox_ctrl fnic_tx

.PHONY: all clean
