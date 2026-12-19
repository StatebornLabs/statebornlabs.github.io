CC ?= cc
CFLAGS ?= -std=c11 -O3 -Wall -Wextra -Werror
PYTHON ?= python3
TR05 = tr-2026-05/stateborn_tr05_collar_verify.c
TR06 = tr-2026-06/stateborn_tr06_applied_verify.c
TR07 = tr-2026-07/collar.c
TR08 = tr-2026-08/policy.c

.PHONY: all verify verify-gpr check-files clean

all: verify

check-files:
	@if command -v sha256sum >/dev/null 2>&1; then \
		sha256sum -c SHA256SUMS.txt; \
	else \
		shasum -a 256 -c SHA256SUMS.txt; \
	fi

# Always compile all sources fresh. Never accept a stale binary on a rebuild.
verify: check-files
	$(CC) $(CFLAGS) $(TR05) -o tr05_verify
	./tr05_verify
	$(CC) $(CFLAGS) $(TR06) -o tr06_verify
	./tr06_verify
	$(CC) $(CFLAGS) $(TR07) -o tr07_verify
	./tr07_verify
	$(CC) $(CFLAGS) $(TR08) -o tr08_verify
	./tr08_verify
	cd tr-2026-07 && $(PYTHON) -S verify_tr07.py
	cd tr-2026-08 && $(PYTHON) -S verify_tr08.py

verify-gpr: check-files
	$(CC) $(CFLAGS) -mgeneral-regs-only $(TR05) -o tr05_verify_gpr
	./tr05_verify_gpr
	$(CC) $(CFLAGS) -mgeneral-regs-only $(TR06) -o tr06_verify_gpr
	./tr06_verify_gpr
	$(CC) $(CFLAGS) -mgeneral-regs-only $(TR07) -o tr07_verify_gpr
	./tr07_verify_gpr
	$(CC) $(CFLAGS) -mgeneral-regs-only $(TR08) -o tr08_verify_gpr
	./tr08_verify_gpr

clean:
	rm -f tr05_verify tr05_verify_gpr tr06_verify tr06_verify_gpr tr07_verify tr07_verify_gpr tr08_verify tr08_verify_gpr
