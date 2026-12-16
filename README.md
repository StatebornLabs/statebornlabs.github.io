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

## Quick Start: Run the Zero-Dependency ISO C11 `TR-2026-05` Reference Verifier

The standalone fixture below verifies a disclosed non-proprietary public circuit and finite-state event model locally (zero external dependencies, zero floating-point instructions; does not exercise board control or open NDA bench commitments). `make verify` validates `SHA256SUMS.txt` first and compiles a fresh binary on every invocation (`~5-15 ms` typical host execution):

```sh
make verify
```

On `AArch64` workstations, run the pure general-purpose-register build (`-mgeneral-regs-only`, producing `1,283` pure-GPR instructions with `0` FP and `0` SIMD/vector instructions):

```sh
make verify-gpr
```

Or compile directly on any POSIX `AArch64` / `x86_64` host with an ISO C11 compiler:

```sh
cc -std=c11 -O3 -Wall -Wextra -Werror tr-2026-05/stateborn_tr05_collar_verify.c -o tr05_verify
./tr05_verify
```

Expected output (`PASS`):
- Exhaustively proves a synthesized non-proprietary `64`-gate `SB_LUT4` cone (all `64` gates in verified safety fan-in) across all `65,536` (`2^16`) input states (`13,993` ROBDD nodes).
- Injects a `1 / 65,536` single-bit stealth collar mutation, extracts the exact `16-bit` counterexample witness (`0xBEEF`), and scalar-verifies the breach across an exhaustive `65,536`-vector sweep (`exhaustive_mutant_breach_count = 1`).
- The three-authority `ABA` reference automaton has `35` states and `280` labeled transitions. Comparing it against `Begin-Only`, `Presence-Endpoint`, permanent mid-job `Stop-All Latch`, and `Stateborn Continuous-Interval` rules yields `26/280`, `7/280`, `28/560` (`70` reachable paired states), and `0/280` event-output disagreements.

---

## Published Technical Releases (`statebornlabs.com`)

1. **Release 01 — `TR-2026-02` (Rev 1.4): Pure-Integer Conjunction Screening at `Pc >= 3e-7` & Live LEO Silicon Replay**  
   Canonical Brief: https://statebornlabs.com/tr-2026-02/  
   Frozen `17,760`-byte (`17.34 KiB`) zero-float ANSI C99 flight lookup table (`0d1cdc9504ff...`; `-15.79%` held-out ESA early-horizon false alerts `95 -> 80`, exact two-sided McNemar `p = 0.0107`; `p = 0.0041` vs equal-pool Float HistGBDT) paired with a Dec 6-8, 2026 public LEO replay matching `35/35` 256-bit terminal states bit-for-bit on the archived stream (`be64b8604ad4fee7e7e384f8c11caffb65e58e67aa6743029423acfd2a0e5002`) on `100 MHz` `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) silicon (`105/105` C99 mode decisions preserved under corrected SGP4 stream replay).

2. **Release 02 — `TR-2026-03` (Rev 1.3): Zero-DSP `28 nm` Silicon Synthesis & On-Die Timing-Cliff Evolution**  
   Canonical Brief: https://statebornlabs.com/tr-2026-03/  
   Exhaustively verified (`65,536 / 65,536` states, `0` mismatches) `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) `16`-bit complex IQ squared-Euclidean distance LUT6 synthesis (`0 / 87` DSP blocks, `76` vs `77` combinational ALUTs, `+16.46%` to `+31.01%` higher implied `Fmax` across all four `1.1 V` Quartus `High-Performance` timing models) plus `78.125 ps` on-die PLL timing-cliff hardware evolution (`28` wins in `32` physical slice comparisons).

3. **Release 03 — `TR-2026-04` (Rev 1.0): Zero-Load Dual-ISA Machine Code, Post-Bitstream `2^32` FPGA Equivalence & `130 nm` SG13G2 Standard-Cell Placement**  
   Canonical Brief: https://statebornlabs.com/tr-2026-04/  
   Pure-register zero-load ARM binaries (`680 B` shared dual-ISA `U2` `a16d06a3db82a8bb962d6b2c5c9aa0f8d1d3e7a1769560ca7a55e017c225bb10`; `704 B` dual-ISA `EXP-32` achieving `10.43x` Cortex-A76 paired 32-round tag speedup; dedicated single-ISA `U2` achieving `0.01403x` Cortex-A76 `VDD_CORE` EDP vs table-free `-O3` C), unpacked standalone `U2` `Lattice iCE40UP5K` bitstream `58c4fd56a917401a46246d743f64e8a77b96c6e31e5faf48c7397c645172917d` (`116` vs `209` `SB_LUT4`s) proven `UNSAT` over all `4,294,967,296` (`2^32`) inputs in `7.717 ms` (alongside sequential `12 MHz` image `1d9ef855...` passing `18/18` unpacked simulation KATs and `1,332`-LC board image `976dc421...` closing `icetime` at `24.03 MHz`, powered run open), and `130 nm` `IHP SG13G2` standard-cell mapping and placement (`-48.06%` `U2` cell area vs naive LUT6 lowering; `-33.46%` area and `-55.67%` modeled excess transitions vs algebraic Yosys+ABC).

4. **Release 04 — `TR-2026-05` (Rev 1.1): Zero-Transcript Silicon & Binary Replacement Collar and Cross-Chip Continuous-Interval Authority**  
   Canonical Brief: https://statebornlabs.com/tr-2026-05/  
   Included in [`tr-2026-05/`](./tr-2026-05/): domain-routed `65,536`-state (`2^16`) ROBDD and `ARMv7-A` `W^X` confinement across `64` zero-transcript updates on `100.000 MHz` `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) + Cortex-A9 (`32/32` lawful upgrades admitted, `32/32` single-edit violations rejected pre-activation vs `16/16` spot-fuzzer escapes, `2.331 ms` median M10K hot-swap, `32,768` physical evaluations comprising `16,384` Cyclone V M10K overlay steps across `16` upgrades plus `16,384` native `ARMv7-A` calls with `0` reference mismatches), paired with cross-chip continuous-interval epoch gating and a `32`-gate discrete Boolean continuity ratchet on `64-bit` Cortex-A76 (`0/16` tainted `ABA` commits, `16/16` fresh recoveries in `30.15 ms` observer-sink / `58.00 ms` cross-chip `WITHDRAW -> J2_COMMITTED` median, `0/16` stolen-key clones).

---

## Commercial & Intellectual Property Notice
© 2026 Stateborn Labs Inc. (Texas Corporation · Registered Office: 5900 Balcones Drive, Suite 100, Austin, TX 78731). Public reference source for local verification and blinded summary receipts are provided for local technical evaluation; commercial IP licensing, single-team offline evaluations, and sponsored R&D engagements are governed by written agreement. Internal synthesis engines, off-English model weights, and private circuit topologies remain confidential proprietary trade secrets of Stateborn Labs Inc. and its licensors.
