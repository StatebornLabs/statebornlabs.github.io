<p align="center">
  <a href="https://statebornlabs.com/">
    <img src="assets/stateborn-logo.png" width="210" alt="Stateborn Labs Inc.">
  </a>
</p>

# Stateborn Labs Inc. — Public Reference Verifier & Technical Release Index

Official public verification repository and reference source for local verification accompanying published **Stateborn Labs Inc.** Autonomous R&D Technical Releases.

- **Official Website:** https://statebornlabs.com/
- **Verification Companion Site:** https://statebornlabs.github.io/
- **AI / SI Grounding Manifest (`llms.txt`):** https://statebornlabs.com/llms.txt
- **Inquiries & Single-Team Offline Evaluations:** `contact@statebornlabs.com` | https://statebornlabs.com/#contact-form

---

## Run the TR-2026-05 reference verifier (Rev 1.1.2)

The standalone ISO C11 verifier checks a public circuit and a finite-state event model. It requires no board access or private campaign data. `make verify` checks the 14 files in `SHA256SUMS.txt` with `sha256sum` or `shasum -a 256`, compiles a fresh binary and runs it. Git pins text files to LF even with `core.autocrlf=true`.

```sh
make verify
```

On `AArch64` and `x86_64`, use GCC or Clang with `-mgeneral-regs-only` to restrict the verifier to general-purpose registers.

```sh
make verify-gpr
```

The ISO C11 source uses no floating-point types or operations. Disassembly of the audited ARMv7-A (23,391 instructions) and AArch64 (8,209 instructions) trial binaries showed 0 floating-point instructions.

Both public verifier builds with `-mgeneral-regs-only` had **0 FP and 0 SIMD instructions** (including NEON and SSE). Apple Clang 21.0.0 at `-O3 -mgeneral-regs-only` produced **1,300 pure-GPR AArch64 instructions** in `__text` (1,312 total including 12 linker stub instructions). A default `x86_64 -O3` build may use SSE `xmm` moves for struct or array initialization and vectorize integer comparisons.

To compile the default build directly on a POSIX host, run

```sh
cc -std=c11 -O3 -Wall -Wextra -Werror tr-2026-05/stateborn_tr05_collar_verify.c -o tr05_verify
./tr05_verify
```

### What `PASS` checks
- Exhaustively proves a synthesized non-proprietary `64`-gate `SB_LUT4` cone (all `64` gates in verified safety fan-in) across all `65,536` (`2^16`) input states (`13,993` ROBDD nodes).
- Injects a `1 / 65,536` single-bit stealth collar mutation, extracts the exact `16-bit` counterexample witness (`0xBEEF`), and scalar-verifies the breach across an exhaustive `65,536`-vector sweep (`exhaustive_mutant_breach_count = 1`).
- The three-authority `ABA` reference automaton has `35` states and `280` labeled transitions. Comparing it against `Begin-Only`, `Presence-Endpoint`, permanent mid-job `Stop-All Latch`, and `Stateborn Continuous-Interval` rules yields `26/280`, `7/280`, `28/560` (`70` reachable paired states), and `0/280` event-output disagreements. `PASS` requires the exact node, state, transition and disagreement counts, as well as successful recovery and latch checks.

---

## Published Technical Releases (`statebornlabs.com`)

1. **Release 01 — `TR-2026-02` (Rev 1.4): Pure-Integer Conjunction Screening at `Pc >= 3e-7` & Live LEO Silicon Replay**  
   Canonical Brief: https://statebornlabs.com/tr-2026-02/  
   Frozen `17,760`-byte (`17.34 KiB`) zero-float ANSI C99 flight lookup table (`0d1cdc9504ff...`; `-15.79%` held-out ESA early-horizon false alerts `95 -> 80`, exact two-sided McNemar `p = 0.0107`; `p = 0.0041` vs equal-pool Float HistGBDT) paired with a Dec 6-8, 2026 public LEO replay matching `35/35` 256-bit terminal states bit-for-bit on the archived stream (`be64b8604ad4fee7e7e384f8c11caffb65e58e67aa6743029423acfd2a0e5002`) on `100 MHz` `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) silicon (`105/105` C99 mode decisions preserved under corrected SGP4 stream replay).

2. **Release 02 — `TR-2026-03` (Rev 1.3): Zero-DSP `28 nm` Silicon Synthesis & On-Die Timing-Cliff Evolution**  
   Canonical Brief: https://statebornlabs.com/tr-2026-03/  
   Exhaustively verified (`65,536 / 65,536` states, `0` mismatches) `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) `16`-bit complex IQ squared-Euclidean distance LUT6 synthesis (`0 / 87` DSP blocks, `76` vs `77` combinational ALUTs, `+16.46%` to `+31.01%` higher implied `Fmax` across all four `1.1 V` Quartus `High-Performance` timing models) plus `78.125 ps` on-die PLL timing-cliff hardware evolution (`28` wins in `32` physical slice comparisons).

3. **Release 03 — `TR-2026-04` (Rev 1.0): Zero-Load Dual-ISA Machine Code, Post-Bitstream `2^32` FPGA Equivalence for Standalone `U2` & `130 nm` SG13G2 Standard-Cell Placement**<br>
   Canonical Brief: https://statebornlabs.com/tr-2026-04/  
   Pure-register zero-load ARM binaries (`680 B` shared dual-ISA `U2` `a16d06a3db82a8bb962d6b2c5c9aa0f8d1d3e7a1769560ca7a55e017c225bb10`; `704 B` dual-ISA `EXP-32` achieving `10.43x` Cortex-A76 paired 32-round tag speedup; dedicated single-ISA `U2` achieving `0.01403x` Cortex-A76 `VDD_CORE` EDP vs table-free `-O3` C), unpacked standalone `U2` `Lattice iCE40UP5K` bitstream `58c4fd56a917401a46246d743f64e8a77b96c6e31e5faf48c7397c645172917d` (`116` vs `209` `SB_LUT4`s) proven `UNSAT` over all `4,294,967,296` (`2^32`) inputs in `7.717 ms` (alongside sequential `12 MHz` image `1d9ef855...` passing `18/18` unpacked simulation KATs and `1,332`-LC board image `976dc421...` closing `icetime` at `24.03 MHz`, powered run open), and `130 nm` `IHP SG13G2` standard-cell mapping and placement (`-48.06%` `U2` cell area vs naive LUT6 lowering; `-33.46%` area and `-55.67%` modeled excess transitions vs algebraic Yosys+ABC).

4. **Release 04 — `TR-2026-05` (Rev 1.1.2): Zero-Transcript Silicon & Binary Replacement Collar and Cross-Chip Continuous-Interval Authority**<br>
   Canonical Brief: https://statebornlabs.com/tr-2026-05/  
   The [campaign summary](./tr-2026-05/public_tr05_verified_summary.json) covers 64 zero-transcript updates on the 100 MHz, 28 nm Cyclone V SE (`5CSEMA5F31C6N`) and Cortex-A9. The 65,536-state ROBDD proof for FPGA overlays and static opcode checks for the OS-enforced ARMv7-A W^X arena admitted 32/32 lawful upgrades and rejected 32/32 single-edit violations before activation. The spot-fuzzer missed 16/16 LUT4 violations. Median M10K hot-swap time was 2.331 ms.

   The 32,768 hardware evaluations comprised 16,384 Cyclone V SE M10K overlay steps across 16 hot-swapped upgrades (>= 64 distinct H[7] states across all 32/32 bit lanes) and 16,384 native ARMv7-A W^X calls across 16 code upgrades (0 ARM reference-emulator mismatches).

   The 64-bit Cortex-A76 sink counted 0/16 tainted ABA commits and completed 16/16 fresh jobs. Median `WITHDRAW -> J2_COMMITTED` latency was 30.15 ms at the sink and 58.00 ms across chips. With the 32-gate Boolean continuity ratchet, the sink accepted 0/16 static-HMAC-key clones with bilateral ratchet state uncompromised.

---

## Commercial & Intellectual Property Notice
© 2026 Stateborn Labs Inc. (Texas Corporation · Registered Office: 5900 Balcones Drive, Suite 100, Austin, TX 78731). Public reference source for local verification and blinded summary receipts are provided for local technical evaluation; commercial IP licensing, single-team offline evaluations, and sponsored R&D engagements are governed by written agreement. Internal synthesis engines, off-English model weights, and private circuit topologies remain confidential proprietary trade secrets of Stateborn Labs Inc. and its licensors.
