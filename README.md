<p align="center">
  <a href="https://statebornlabs.com/">
    <img src="assets/stateborn-logo.png" width="210" alt="Stateborn Labs Inc.">
  </a>
</p>

# Stateborn Labs Inc. — Public Reference Verifiers & Technical Release Index

Official public verification repository and open reference harnesses for published **Stateborn Labs Inc.** Autonomous R&D Technical Releases.

- **Official Website:** https://statebornlabs.com/
- **AI / SI Grounding Manifest (`llms.txt`):** https://statebornlabs.com/llms.txt
- **Inquiries & Single-Team Offline Evaluations:** `contact@statebornlabs.com` | https://statebornlabs.com/#contact-form

---

## Quick Start: Run the Zero-Dependency ISO C11 `TR-2026-05` Verifier (`< 15 ms`, `0` Floats)

```sh
make verify
```

Or compile directly on any POSIX `AArch64` / `x86_64` workstation with a C11 compiler (pass `-mgeneral-regs-only` on `AArch64` for `1,283` pure-GPR instructions with `0` FP and `0` SIMD/vector instructions):

```sh
cc -std=c11 -O3 -Wall -Wextra -Werror tr-2026-05/stateborn_tr05_collar_verify.c -o tr05_verify
./tr05_verify
```

Expected output (`PASS`):
- Exhaustively proves a synthesized non-proprietary `64`-gate `SB_LUT4` cone (all `64` gates in verified safety fan-in) across all `65,536` (`2^16`) input states (`13,993` ROBDD nodes).
- Injects a `1 / 65,536` single-bit stealth collar mutation, extracts the exact `16-bit` counterexample witness (`0xBEEF`), and scalar-verifies the breach across an exhaustive `65,536`-vector sweep (`exhaustive_mutant_breach_count = 1`).
- Exhaustively traverses all `35` states and `280` transitions of the 3-authority `ABA` continuous-interval reference automaton across `Begin-Only` (`26` errors), `Presence-Endpoint` (`7` errors), permanent-dip `Stop-All Latch` (`28` availability errors), and `Stateborn Continuous-Interval` (`0` errors).

---

## Published Technical Releases (`statebornlabs.com`)

1. **Release 01 — `TR-2026-02` (Rev 1.4): Pure-Integer Conjunction Screening at `Pc >= 3e-7` & Live LEO Silicon Replay**  
   Canonical Brief: https://statebornlabs.com/tr-2026-02/  
   Frozen `17,760`-byte (`17.34 KiB`) zero-float ANSI C99 flight lookup table (`0d1cdc9504ff...`; `-15.79%` held-out ESA early-horizon false alerts `95 -> 80`, exact two-sided McNemar `p = 0.0107`; `p = 0.0041` vs equal-pool Float HistGBDT) paired with a Dec 6-8, 2026 public LEO replay (`be64b8604ad4fee7e7e384f8c11caffb65e58e67aa6743029423acfd2a0e5002`) matching `35/35` 256-bit terminal states bit-for-bit on `100 MHz` `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) silicon.

2. **Release 02 — `TR-2026-03`: Zero-DSP `28 nm` Silicon Synthesis & On-Die Timing-Cliff Evolution**  
   Canonical Brief: https://statebornlabs.com/tr-2026-03/  
   Exhaustively verified (`65,536 / 65,536` states, `0` mismatches) `28 nm` Cyclone V `16`-bit complex IQ squared-Euclidean distance LUT6 synthesis (`0 / 87` DSP blocks, `76` vs `77` combinational ALUTs, `+16.46%` to `+31.01%` higher implied `Fmax` across all four `1.1 V` Quartus `High-Performance` timing models) plus `78.125 ps` on-die PLL timing-cliff hardware evolution.

3. **Release 03 — `TR-2026-04`: Zero-Load Dual-ISA Machine Code, Post-Bitstream `2^32` FPGA Equivalence & `130 nm` SG13G2 Standard-Cell Placement**  
   Canonical Brief: https://statebornlabs.com/tr-2026-04/  
   Pure-register zero-load ARM kernels and single-blob Dual-ISA (`AArch64` + `ARMv7-A`) machine payloads (`680 B` shared `U2` `a16d06a3db82a8bb962d6b2c5c9aa0f8d1d3e7a1769560ca7a55e017c225bb10`; up to `10.43x` paired 32-round tag speedup and `0.01403x` single-ISA `VDD_CORE` EDP on Cortex-A76), unpacked `Lattice iCE40UP5K` bitstreams (`58c4fd56a917401a46246d743f64e8a77b96c6e31e5faf48c7397c645172917d`, `116` vs `209` `SB_LUT4`s proven `2^32` `UNSAT` in `7.717 ms`), and direct `130 nm` `IHP SG13G2` CMOS synthesis (`-48.06%` area vs naive LUT6 lowering; `-33.46%` area and `-55.67%` modeled excess transitions vs algebraic Yosys+ABC).

4. **Release 04 — `TR-2026-05` (Rev 1.1): Zero-Transcript Silicon & Binary Replacement Collar and Cross-Chip Continuous-Interval Authority**  
   Canonical Brief: https://statebornlabs.com/tr-2026-05/  
   Included in [`tr-2026-05/`](./tr-2026-05/): domain-routed `2^16` (`65,536`-state) ROBDD and `ARMv7-A` `W^X` confinement across `64` zero-transcript updates on `100.000 MHz` `28 nm` Cyclone V SE (`5CSEMA5F31C6N`) + Cortex-A9 (`32/32` lawful upgrades admitted, `32/32` single-edit violations rejected pre-activation vs `16/16` spot-fuzzer escapes, `2.331 ms` median M10K hot-swap, `32,768` physical evaluations, `0` reference mismatches), paired with cross-chip continuous-interval epoch gating and a `32`-gate discrete Boolean continuity ratchet on `64-bit` Cortex-A76 (`0/16` tainted `ABA` commits, `16/16` fresh recoveries in `30.15 ms` observer-sink / `58.00 ms` cross-chip `WITHDRAW -> J2_COMMITTED` median, `0/16` stolen-key clones).

---

## Commercial & Intellectual Property Notice
© 2026 Stateborn Labs Inc. (Texas Corporation · Registered Office: 5900 Balcones Drive, Suite 100, Austin, TX 78731). Public reference verifiers and blinded summary receipts are provided for local technical verification; commercial IP licensing, single-team offline evaluations, and sponsored R&D engagements are governed by written agreement. Internal synthesis engines, off-English model weights, and private circuit topologies remain confidential proprietary trade secrets of Stateborn Labs Inc. and its licensors.
