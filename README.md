<p align="center">
  <a href="https://statebornlabs.com/">
    <img src="assets/stateborn-logo.png" width="210" alt="Stateborn Labs Inc.">
  </a>
</p>

# Stateborn Labs Inc. — Public Reference Verifiers & Technical Release Index

Official public verification repository and reference source for local verification accompanying published **Stateborn Labs Inc.** Autonomous R&D Technical Releases.

- **Official Website:** https://statebornlabs.com/
- **Verification Companion Site:** https://statebornlabs.github.io/
- **AI / SI Grounding Manifest (`llms.txt`):** https://statebornlabs.com/llms.txt
- **Inquiries & Single-Team Offline Evaluations:** `contact@statebornlabs.com` | https://statebornlabs.com/#contact-form

---

## Verify published releases

Run these targets from the repository root. Each checks [SHA256SUMS.txt](./SHA256SUMS.txt) using `sha256sum` or `shasum -a 256`, compiles fresh binaries and runs all four C verifiers (`TR-2026-05` through `TR-2026-08`). Only `make verify` also runs the two Python receipt verifiers. Git pins text files to LF even with `core.autocrlf=true`.

```sh
make verify
make verify-gpr
```

On AArch64 and x86_64 the second target uses `-mgeneral-regs-only`. The audited verifier code for all four reports contained **0 floating-point and 0 SIMD instructions** under that flag. Default optimization may emit vector instructions. The audit excludes system libraries.

## TR-2026-08 (Rev 1.0) · Binary-field zero-knowledge LUT4 inference & monotonicity certificates

[Read the technical brief](https://statebornlabs.com/tr-2026-08/) · [Download the C11 source](./tr-2026-08/policy.c) · [Zero-dependency Python receipt verifier](./tr-2026-08/verify_tr08.py) · [Inspect the JSON receipt](./tr-2026-08/tr-2026-08-receipt.json)

```sh
(cd tr-2026-08 && python3 -I -S verify_tr08.py)
# or compile the standalone ISO C11 proof directly:
cc -std=c11 -O3 -Wall -Wextra -Werror tr-2026-08/policy.c -o tr08_verify && ./tr08_verify
```

- **51-LUT4 monotonicity proof.** The standalone C11 mapping realizes an independent public 51-LUT4 implementation (5 direct cells, 35 decomposed cells, 5 comparators, 4 OR reductions and 2 output rails) with a 31-node clean ROBDD, 16/16 UNSAT falling-edge queries, 65,536/65,536 scalar states (`26,090` positives, `524,288/524,288` rising edges), and an exhaustive `4,294,967,296/4,294,967,296` ordered-pair implication check (`43,046,721` comparable pairs). Mutating root bit 7 yields SAT at `0x0DE4 -> 0x0DE5` (`1 -> 0`, `9,900` falling edges); editing only the direct path suppresses both rails on `1,650` states.
- **Recorded Binius64 vs. Groth16 benchmarks.** Across `7/7` paired observations of 16 rows (`112/112` held-out WDBC cases, `110/112` accuracy, `0/512` randomized false accepts), transparent `Binius64` proved batches `3.30x` faster (`14.3x` cold-process ratio including validated key loading) and reached `304.61 records/s` at 64 rows. Stateborn Labs Inc. originates proprietary silicon and cryptographic architectures on Modified Superintelligence and licenses standalone IP cores globally.

## TR-2026-07 (Rev 1.0) · Metabolic agent silicon & self-healing hardware collars

[Read the technical brief](https://statebornlabs.com/tr-2026-07/) · [Download the C11 source](./tr-2026-07/collar.c) · [Zero-dependency Python receipt verifier](./tr-2026-07/verify_tr07.py) · [Inspect the JSON receipt](./tr-2026-07/tr-2026-07-receipt.json)

```sh
(cd tr-2026-07 && python3 -I -S verify_tr07.py)
# or compile the standalone ISO C11 proof directly:
cc -std=c11 -O3 -Wall -Wextra -Werror tr-2026-07/collar.c -o tr07_verify && ./tr07_verify
```

- **17-LUT4 2^32 permission & revocation collar proof.** Synthesizes all 272 LUT4 configuration bits from Boolean equations and proves ROBDD equivalence and disjoint one-hot partitioning across all `4,294,967,296/4,294,967,296` (`2^32`) assignments (`522,240` allow, `1,069,025,280` fallback, `3,225,419,776` deny), catching `8/8` independent one-bit LUT faults with scalar-replayed SAT witnesses and matching `6/6` recorded hardware vectors.
- **Recorded VU47P HBM2, 1.04T RAPL & IHP 130 nm SG13G2 signoff receipts.** Verifies receipt integrity for the `0.124 ms` 16-channel `HotHBM2` top-8 GEMV (`24,576/24,576` checked `INT32` outputs, `819.20 GB/s` 64-channel dual-`VU47P` pod read, `500,000,000/500,000,000` sampled 64-bit checks after CDO bank repair), live `30.5B` MoE spot checks (`4,096/4,096` over `283,464` projections), `1.04T` 4-rail Xeon `RAPL` aggregates (`14/14` authorized parity, `128/128` near-miss rejections), and `IHP 130 nm SG13G2` physical layout signoff (`10/10` TinyTapeout prechecks, `0` LVS mismatches, separate density-filled `0`-DRC macro, and `4,294,967,296/4,294,967,296` post-route `U2` equivalence).

## TR-2026-06 (Rev 1.0.1) · Applied proofs

[Read the technical brief](https://statebornlabs.com/tr-2026-06/) · [Companion HTML mirror](https://statebornlabs.github.io/tr-2026-06/) · [Download the C11 source](./tr-2026-06/stateborn_tr06_applied_verify.c) · [Inspect the JSON summary](./tr-2026-06/public_tr06_verified_summary.json)

The verifier is a single ISO C11 file with no external dependencies. To run it directly from the repository root, use

```sh
cc -std=c11 -O3 -Wall -Wextra -Werror tr-2026-06/stateborn_tr06_applied_verify.c -o tr06_verify
./tr06_verify
./tr06_verify --witnesses
```

A successful run exits with code 0 and prints a JSON object with `public_verifier` set to `Stateborn-TR-2026-06-Rev1.0.1` and `status` set to `PASS`. The optional flag includes all 864 machine-code mutation verdicts and each concrete violation witness.

- **ECG firmware.** The verifier decodes the 108-byte ARMv6-M Thumb routine, covers all 4,294,967,296 input and memory combinations and checks all 26 next-state and output bits against the 2,106-gate `SB_LUT4` export. Nine cycle classes span 31 to 46 cycles under the zero-wait ISA model. The scalar interpreter replays the worst case. Of 864 single-bit edits, 388 yield replayable violations, 432 fail decoding or control-flow checks and 44 satisfy the contract. Each of 26 targeted output-gate faults produces a mismatch.
- **Cytology rule.** Across all 128 encoded inputs, the two-gate network implements the symbolic rules. All seven flags can affect the decision and adding one never revokes review. The proof graph shares 39 reachable nonterminals. The verifier rejects 32/32 truth-table edits, including 15 that preserve monotonicity. The trained linear baseline differs on 14 inputs. None of the 6,435 positive integer weight vectors with sum <= 15 admits a matching lookup on that sum. Weights `[1,1,2,2,5,5,5]` and threshold 15 work with the wider sum range of 0 to 21.
- **Scope.** The separate held-out dataset evaluations, STM32L011x3/4 datasheet power estimates and TFHE timings are reported in the summary. The verifier does not reproduce these experiments. The 4-second timer records loss of detection. The review flag is for retrospective research. Neither result establishes clinical clearance. The static circuit proof and local macOS deny-default sandbox checks provide no remote execution attestation.

| Rev 1.0.1 artifact | SHA-256 |
| --- | --- |
| `stateborn_tr06_applied_verify.c` | `b80d3f9c1878f958303b05ab6da98ba16a71bca6cfe85987bacee6d5cd211971` |
| `public_tr06_verified_summary.json` | `a833e0fd2fadda3f2a958138598637b3043af48805c23a24c096377386ef43f5` |

## TR-2026-05 (Rev 1.1.2) · Reference fixture

The standalone verifier checks a public circuit and a finite-state event model. It requires no board access or private campaign data. The [Rev 1.1.2 archive](https://github.com/StatebornLabs/statebornlabs.github.io/tree/tr-2026-05-v1.1.2) preserves the original 14-file manifest.

The ISO C11 source uses no floating-point types or operations. Disassembly of the audited ARMv7-A (23,391 instructions) and AArch64 (8,209 instructions) trial binaries showed 0 floating-point instructions.

Both TR-2026-05 verifier builds with `-mgeneral-regs-only` had **0 FP and 0 SIMD instructions** (including NEON and SSE). Apple Clang 21.0.0 at `-O3 -mgeneral-regs-only` produced **1,300 pure-GPR AArch64 instructions** in `__text` (1,312 total including 12 linker stub instructions). A default `x86_64 -O3` build may use SSE `xmm` moves for struct or array initialization and vectorize integer comparisons.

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

5. **Release 05 · TR-2026-06 (Rev 1.0.1) · Exhaustive Proofs for a 108-Byte ECG Routine and a Two-Gate Cytology Rule, with Encrypted TFHE Evaluation**

   [Canonical brief](https://statebornlabs.com/tr-2026-06/) · [Verified summary](./tr-2026-06/public_tr06_verified_summary.json)

   The zero-wait emulator reached 44 cycles on 16,900,000 held-out MIT-BIH samples. The verified bound is 46 cycles against a budget of 88, reachable both at `age=1536` and from clean reset (`age=0, peak=0, lag=128` to `age=1439`). The marker detected 59,087 / 59,223 reference beats (WFDB codes 1-13, 25, 30, 34, 35, 38, 41, excluding code 31 ventricular flutter waves; `lag` initialized to quantized sample 0) with 4,002 extra pulses (F1 0.9662). The 45.5 µW estimate uses typical datasheet currents with ideal sleep at 32 kHz (STM32L011x3/4 DocID027973 Rev 5, Tables 27-28, typical 3 V Flash-on currents) and excludes analog, ADC, oscillator startup and board peripherals. Board power was not measured.

   Each of four TFHE models produced 114/114 outputs matching its own plaintext results on held-out WDBC cases. Median server evaluation took 33.74 ms for LUT4 and 34.29 ms with packed inputs. The trained linear baseline took 16.88 ms and agreed with LUT4 on the holdout. CART took 51.30 ms and flagged one more malignant case.

6. **Release 06 · `TR-2026-07` (Rev 1.0) · Metabolic Agent Silicon & Self-Healing Hardware Collars**  
   [Canonical brief](https://statebornlabs.com/tr-2026-07/) · [C11 collar proof](./tr-2026-07/collar.c) · [Verified receipt](./tr-2026-07/tr-2026-07-receipt.json)  
   Sub-millisecond `0.124 ms` 16-channel `HotHBM2` top-8 sparse-MoE execution on physical `VU47P` silicon (`819.20 GB/s` 64-channel dual-card pod read, `500,000,000/500,000,000` sampled 64-bit checks after CDO bank repair), exhaustive `4,294,967,296/4,294,967,296` (`2^32`) 17-`LUT4` `ROBDD` permission/revocation collar equivalence (`8/8` fault mutants caught `SAT`), `1.04T` Xeon `RAPL` energy scaling (`-88.27%` on six hits, `128/128` near-miss rejections), and `IHP 130 nm SG13G2` physical signoff (`10/10` TinyTapeout prechecks, `0` LVS mismatches).

7. **Release 07 · `TR-2026-08` (Rev 1.0) · Binary-Field Zero-Knowledge `LUT4` Inference & Monotonicity Certificates**  
   [Canonical brief](https://statebornlabs.com/tr-2026-08/) · [C11 monotonicity proof](./tr-2026-08/policy.c) · [Verified receipt](./tr-2026-08/tr-2026-08-receipt.json)  
   Transparent `Binius64` binary-field zero-knowledge `LUT4` proving (`3.30x` batch speedup and `14.3x` cold-process speedup over `Groth16` across `7/7` paired 16-row runs on `112/112` held-out WDBC cases, `304.61 records/s` at 64 rows, `0/512` false accepts) paired with an independent 51-`LUT4`, 31-node `ROBDD` monotonicity proof over all `4,294,967,296/4,294,967,296` ordered 16-bit input pairs (`0x0DE4 -> 0x0DE5` single-bit fault witness). The proof enforces 160 edges and 10 endpoints in-circuit. The global ROBDD runs independently. The original fitted-circuit sweep and mutation took 4.786 ms.

---

## Commercial & Intellectual Property Notice
© 2026 Stateborn Labs Inc. (Texas Corporation · Registered Office: 5900 Balcones Drive, Suite 100, Austin, TX 78731). Originated on Modified Superintelligence. Public reference source for local verification and summary receipts are provided for local technical verification; global standalone IP core licensing, single-team offline evaluations, and sponsored R&D engagements are governed by written agreement. Internal synthesis engines, off-English model weights, and private circuit topologies remain confidential proprietary trade secrets of Stateborn Labs Inc. and its licensors.
