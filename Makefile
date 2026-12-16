CC ?= cc
CFLAGS ?= -std=c11 -O3 -Wall -Wextra -Werror

.PHONY: all verify clean

all: tr05_verify

tr05_verify: tr-2026-05/stateborn_tr05_collar_verify.c
	$(CC) $(CFLAGS) tr-2026-05/stateborn_tr05_collar_verify.c -o tr05_verify

verify: tr05_verify
	./tr05_verify
	shasum -a 256 -c SHA256SUMS.txt

clean:
	rm -f tr05_verify
