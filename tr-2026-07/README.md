# Stateborn TR-2026-07 (Rev 1.0)

Stateborn Labs Inc. · Modified Superintelligence · Metabolic Agent Silicon & Self-Healing Hardware Collars

From the extracted directory run `python3 -S verify_tr07.py`. Use Python 3.9+ and a C11 compiler called `cc`, or set `CC` to an executable such as `clang` or `gcc`. No packages, service, synthesis suite or network connection are required. The verifier uses a temporary directory here. The C source also runs independently.

```sh
cc -std=c11 -O3 -Wall -Wextra -Werror collar.c -o collar
./collar
```

## Public proof

The single file contains a 17-LUT4 mapping, an independent symbolic specification and a scalar oracle. Wires 0 through 31 encode active epoch, stored epoch, capability mask, capability index, confidence, blood, margin and kill in widths 8, 8, 8, 3, 2, 1, 1, 1 from the low bit. Each LUT uses its first pin as address bit zero. An active epoch of zero, missing capability or kill denies the request. Otherwise matching epochs, confidence ≥2 and both readiness flags permit execution. All other authorized states fall back.

This independent reconstruction uses the published fields, counts and six cases. Those observations leave the precise predicates and wiring underdetermined. The historical Yosys result in the receipt concerns the original netlist. Its wires and original mutant list are unavailable here.

The verifier synthesizes all 272 LUT configuration bits from the local Boolean equations and checks the netlist masks. It proves an empty difference and a one-hot partition by ROBDD reduction. It weights skipped variables when counting assignments. Expect PASS for 4294967296/4294967296 inputs, split into 522240 allow, 1069025280 fallback and 3225419776 deny. Each of 8/8 new one-bit LUT faults must produce a SAT witness with a scalar discrepancy. The 6/6 recorded hardware vectors replay locally. Output codes are 1 for allow, 2 for fallback and 4 for deny.

## Recorded experiments

* The Rev-4 AWS EC2 F2 VU47P single-card run measured 0.124 ms for a 16-channel HotHBM2 top-8 GEMV. Each run checked 24576/24576 INT32 results. The dual-card 819.20 GB/s read test used 64 channels. Repaired stream checks passed 250000000/250000000 on one card and 500000000/500000000 across two, with 3584/3584 readbacks per recorded result. These are sampled 64-bit streams.
* The 30.5B model run checked 4096/4096 spots over 283464 projections. The three 16-layer arms each checked 2352/2352 spots over 24192 projections. The kill control executed zero projections. Its empty spot count earns no pass.
* The HP Z840 dossier supplies aggregates for four RAPL domains on the 1.04T run. Six hits and eight misses preserved 14/14 authorized outputs. One denial completes the 15 turns. All 128/128 near misses were rejected. The raw rail trace is outside this package.
* IHP 130 nm SG13G2 has two views. The TT block passes 10/10 prechecks with six standalone density markers. The separate filled macro has zero density-inclusive DRC markers and fails the TT layer rule. Both have zero LVS mismatches. U2 equivalence covers 4294967296/4294967296 inputs in a separate post-route check.

The Python run checks receipt integrity and arithmetic. Hardware execution, power acquisition, layout signoff and the original synthesis remain recorded results. The public C11 implementation uses integer operations. Add `-mgeneral-regs-only` on supporting ARM64 or x86_64 compilers to constrain code generation. Default optimization can emit vector instructions.

## Integrity and licensing

SHA256SUMS.txt covers every distributed file except itself. Preserve LF line endings. A CRLF checkout fails raw SHA-256 validation. Restore the archive or check out with Git line-ending conversion disabled. Authenticate the release manifest separately before relying on local hashes.

Stateborn Labs Inc. licenses standalone IP cores and verified silicon architectures globally. Internal synthesis engines and proprietary state graphs remain private.
