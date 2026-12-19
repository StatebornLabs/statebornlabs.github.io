# Stateborn TR-2026-08 (Rev 1.0)

Stateborn Labs Inc. · Modified Superintelligence · Binary-Field Zero-Knowledge LUT4 Inference & Monotonicity Certificates

Run `python3 -S verify_tr08.py` in the extracted directory. Supply Python 3.9+ and a C11 compiler called `cc`, or set `CC` to a compiler executable such as `gcc` or `clang`. No packages, proof libraries, patient records or network connection are required. The verifier uses a temporary directory here. To run just the independent public proof use the commands below.

```sh
cc -std=c11 -O3 -Wall -Wextra -Werror policy.c -o policy
./policy
```

## From five masks to 51 cells

The WDBC experiment commits to four leaf LUT4s and a root LUT4. Each leaf reads a successive low-to-high nibble of the 16 flags. Leaf 0 addresses root bit 0. The proof enforces 160/160 rising edges and 10/10 endpoints locally. A separate ROBDD checks the global property.

The supplied example uses deliberately chosen public masks E8A0, E0A0, A888, E880 and FEE8. They match the reported counts and witness. They carry no claim of identity with the hidden model, its root or its predictive performance. A new 51-LUT4 implementation uses 5 direct cells and 35 independently decomposed cells, 5 comparators, 4 OR reductions and 2 output rails. This is a logical mapping before optimization.

The clean ROBDD has 31 reachable nonterminals. All 16/16 falling-edge queries are UNSAT. Scalar evaluation agrees over 65536/65536 states with 26090 positives and 524288/524288 rising edges checked. A second miter considers all 4294967296/4294967296 ordered pairs of 16-bit inputs. It checks the implication that raising flags preserves review. Exactly 43046721 pairs are comparable in the specified direction, including equality. The other pairs satisfy the implication vacuously. This additional test concerns the public mapping only.

Changing root bit 7 in both paths yields SAT at 0x0DE4 → 0x0DE5 with output 1 → 0, 24440 positives and 9900 falling edges. Editing only the direct path suppresses both rails on exactly 1650 states. The C program reports CPU and elapsed microseconds for the entire in-process check. Both exclude compilation and process launch. The original local check took 4.786 ms on its own circuit.

## Recorded experiments

The receipt contains all 7/7 paired observations of 16 rows, covering 112/112 held-out WDBC cases. Binius64 proved a batch 3.30× faster than Groth16 on average. The 14.3× cold-process ratio includes validated key loading. Verification took 83.92× as long and proofs occupied 336336 versus 192 bytes. One 64-row reuse measured 304.61 records/s on Binius64 alone.

The original test scored 110/112 with recall 40/42 and specificity 70/70. The proof starts at encoded flags. The 512/512 randomized rejections comprise four groups of 128, with 0/512 false accepts. Separate controls include 128/128 malformed flags and 8/8 relaxed-relation receipts. The full end-to-end soundness bound remains open.

The verifier recomputes statistics and checks recorded results. It does not retrain WDBC, open commitments, replay proof transcripts or repeat the original rejection trials. The public example is independent of hidden masks, salts and private rows.

## Integrity and licensing

SHA256SUMS.txt covers every distributed file except itself. Preserve LF line endings. A CRLF checkout fails raw SHA-256 validation. Restore the archive or check out with Git line-ending conversion disabled. Authenticate the release manifest separately before relying on local hashes.

Stateborn Labs Inc. licenses standalone IP cores and verified silicon architectures globally. Internal synthesis engines and proprietary state graphs remain private.
