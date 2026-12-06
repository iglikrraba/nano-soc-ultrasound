# Host-side C tools.  The Python tooling is in host/*.py; this Makefile exists
# only for the full-rate RF sender the arm-gate sign-off needs, because CPython
# cannot pace a 5-angle frame at 12.7 FPS.
#
#   make -C host            # build host/rf_send
#   make -C host clean      # remove it
#
# The binary is gitignored.  CC/CFLAGS can be overridden as usual.

CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra -Werror -std=c11

.PHONY: all clean
all: rf_send

rf_send: rf_send.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f rf_send
