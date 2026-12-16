CC ?= cc
CFLAGS ?= -std=c11 -O3 -Wall -Wextra -Werror
SOURCE = tr-2026-05/stateborn_tr05_collar_verify.c

.PHONY: all verify verify-gpr check-files clean

all: verify

check-files:
	@if command -v sha256sum >/dev/null 2>&1; then \
		sha256sum -c SHA256SUMS.txt; \
	else \
		shasum -a 256 -c SHA256SUMS.txt; \
	fi

verify: check-files
	$(CC) $(CFLAGS) $(SOURCE) -o tr05_verify
	./tr05_verify

verify-gpr: check-files
	$(CC) $(CFLAGS) -mgeneral-regs-only $(SOURCE) -o tr05_verify_gpr
	./tr05_verify_gpr

clean:
	rm -f tr05_verify tr05_verify_gpr
