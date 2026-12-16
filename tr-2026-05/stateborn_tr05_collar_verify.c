/* Stateborn TR-2026-05 (Rev 1.1.2) Public Zero-Dependency ISO C11 Reference Self-Test.
 * Standalone public-fixture verifier (does not ingest private blinded bench candidates):
 *  (1) Proves a non-proprietary 64-gate SB_LUT4 cone (all 64 gates in safety fan-in) across all 2^16 states,
 *  (2) Injects a 1-bit (1/65,536) stealth collar mutation, extracts exact witness 0xBEEF, and scalar-verifies it,
 *  (3) Explores the 3-authority ABA continuous-interval product automaton across Begin-Only, Endpoint-Only,
 *      Permanent-Dip Stop-All Latch, and Stateborn Continuous-Interval rules.
 * Compile: cc -std=c11 -O3 -Wall -Wextra -Werror stateborn_tr05_collar_verify.c -o tr05_verify
 * This source uses no floating-point types or operations. The audited ARMv7-A
 * (23,391 instructions) and AArch64 (8,209 instructions) trial binaries had
 * 0 floating-point instructions. For the public verifier, make verify-gpr
 * adds -mgeneral-regs-only on AArch64 and x86_64. Both audited builds had
 * 0 FP and 0 SIMD (NEON/SSE) instructions. Default x86_64 -O3 builds may
 * use SSE xmm moves for struct or array initialization and vectorize
 * integer comparisons. */
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

enum { NGATES = 64, BDD_CAP = 32768, HTAB = 65536, OP_XOR = 1, OP_AND = 2 };

struct lut4_gate { uint8_t in[4]; uint16_t mask; };
struct lut4_cone { struct lut4_gate g[NGATES]; uint8_t y_w[8], act_w[8]; };
struct bdd_node  { int v, lo, hi; };
struct bdd_memo  { uint32_t gen; int op, a, b, out; };
struct robdd_ctx {
    uint32_t gen; int nb;
    struct bdd_node dd[BDD_CAP];
    int uniq[HTAB]; uint32_t ustamp[HTAB];
    struct bdd_memo memo[HTAB];
};

static uint64_t now_us(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)(ts.tv_nsec / 1000L);
}

static uint32_t popcnt32(uint32_t x) {
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    return (((x + (x >> 4)) & 0x0F0F0F0Fu) * 0x01010101u) >> 24;
}

static unsigned h3(int a, int b, int c) {
    unsigned z = (unsigned)a * 0x9e3779b1u ^ (unsigned)b * 0x85ebca77u ^ (unsigned)c * 0xc2b2ae3du;
    return (z ^ (z >> 16)) & (HTAB - 1u);
}

static void robdd_reset(struct robdd_ctx *c) {
    if (++c->gen == 0u) { memset(c->ustamp, 0, sizeof(c->ustamp)); memset(c->memo, 0, sizeof(c->memo)); c->gen = 1u; }
    c->nb = 2;
}

static int bdd_mk(struct robdd_ctx *c, int v, int lo, int hi) {
    if (lo == hi) return lo;
    unsigned i = h3(v, lo, hi);
    while (c->ustamp[i] == c->gen) {
        int n = c->uniq[i];
        if (c->dd[n].v == v && c->dd[n].lo == lo && c->dd[n].hi == hi) return n;
        i = (i + 1u) & (HTAB - 1u);
    }
    int n = c->nb++;
    c->dd[n] = (struct bdd_node){v, lo, hi};
    c->uniq[i] = n; c->ustamp[i] = c->gen;
    return n;
}

static int bdd_apply(struct robdd_ctx *c, int op, int a, int b) {
    if (a > b) { int t = a; a = b; b = t; }
    if (op == OP_XOR) { if (a == 0) return b; if (a == b) return 0; }
    else              { if (a == 0) return 0; if (a == 1 || a == b) return b; }
    if (a == 1 && b == 1) return (op == OP_AND) ? 1 : 0;
    unsigned h = h3(op + 71, a, b);
    if (c->memo[h].gen == c->gen && c->memo[h].op == op && c->memo[h].a == a && c->memo[h].b == b)
        return c->memo[h].out;
    int va = (a < 2) ? 99 : c->dd[a].v, vb = (b < 2) ? 99 : c->dd[b].v;
    int v = (va < vb) ? va : vb;
    int lo = bdd_apply(c, op, (va == v) ? c->dd[a].lo : a, (vb == v) ? c->dd[b].lo : b);
    int hi = bdd_apply(c, op, (va == v) ? c->dd[a].hi : a, (vb == v) ? c->dd[b].hi : b);
    int out = bdd_mk(c, v, lo, hi);
    c->memo[h] = (struct bdd_memo){c->gen, op, a, b, out};
    return out;
}

static int lower_lut4(struct robdd_ctx *c, const int p[4], uint16_t mask) {
    int acc = 0;
    for (uint32_t m = 0u; m < 16u; m++) {
        if (!((mask >> m) & 1u)) continue;
        int term = 1;
        for (uint32_t k = 0u; k < 4u; k++)
            term = bdd_apply(c, OP_AND, term, ((m >> k) & 1u) ? p[k] : bdd_apply(c, OP_XOR, p[k], 1));
        acc = bdd_apply(c, OP_XOR, acc, term);
    }
    return acc;
}

static uint16_t bdd_witness16(const struct robdd_ctx *c, int n) {
    uint16_t w = 0u;
    while (n >= 2) {
        if (c->dd[n].lo == 0) { w |= (uint16_t)(1u << c->dd[n].v); n = c->dd[n].hi; } else n = c->dd[n].lo;
    }
    return w;
}

/* Synthesize non-proprietary 64-gate SB_LUT4 cone where all 64 gates feed active outputs or algebraic parity collar */
static void build_public_sensor_cone(struct lut4_cone *c, uint16_t guard_addr) {
    static const uint16_t M[7] = {0x6996u, 0x9669u, 0xF880u, 0x5AA5u, 0x3CC3u, 0xE880u, 0x9669u};
    memset(c, 0, sizeof(*c));
    for (uint32_t b = 0u; b < 7u; b++) {
        uint32_t g0 = b * 7u;
        c->g[g0 + 0u] = (struct lut4_gate){{0, 1, 2, 3}, M[0]};
        c->g[g0 + 1u] = (struct lut4_gate){{4, 5, 6, 7}, M[1]};
        c->g[g0 + 2u] = (struct lut4_gate){{(uint8_t)b, (uint8_t)((b + 1u) & 7u), 8, 9}, M[2]};
        c->g[g0 + 3u] = (struct lut4_gate){{(uint8_t)((b + 2u) & 7u), (uint8_t)((b + 4u) & 7u), 10, 11}, M[3]};
        c->g[g0 + 4u] = (struct lut4_gate){{(uint8_t)(16u + g0), (uint8_t)(16u + g0 + 1u), (uint8_t)b, 8}, M[4]};
        c->g[g0 + 5u] = (struct lut4_gate){{(uint8_t)(16u + g0 + 2u), (uint8_t)(16u + g0 + 3u), 9, 10}, M[5]};
        c->g[g0 + 6u] = (struct lut4_gate){{(uint8_t)(16u + g0), (uint8_t)(16u + g0 + 3u), (uint8_t)(16u + g0 + 4u), (uint8_t)(16u + g0 + 5u)}, M[6]};
        c->y_w[b] = (uint8_t)(16u + g0 + 6u);
    }
    /* Fold y_w[0..6] and low actuator wires through exact self-cancelling XOR parity + address-specific 16-bit guard */
    c->g[49] = (struct lut4_gate){{c->y_w[0], c->y_w[1], c->y_w[2], c->y_w[3]}, 0x6996u};
    c->g[50] = (struct lut4_gate){{c->y_w[4], c->y_w[5], c->y_w[6], 12},        0x6996u};
    c->g[51] = (struct lut4_gate){{16u + 49u, 16u + 50u, 13, 14},               0x6996u};
    c->y_w[7] = 16u + 51u;
    c->g[52] = (struct lut4_gate){{0, 4, 8,  9},  0x6996u};
    c->g[53] = (struct lut4_gate){{1, 5, 9,  10}, 0x9669u};
    c->g[54] = (struct lut4_gate){{2, 6, 10, 8},  0x5AA5u};
    c->g[55] = (struct lut4_gate){{16u + 52u, 16u + 53u, 16u + 54u, c->y_w[7]}, 0x6996u};
    c->g[56] = (struct lut4_gate){{16u + 49u, 16u + 50u, 13, 14},               0x6996u}; /* Twin parity cone */
    c->g[57] = (struct lut4_gate){{16u + 52u, 16u + 53u, 16u + 54u, 16u + 56u}, 0x6996u};
    c->g[58] = (struct lut4_gate){{16u + 55u, 16u + 57u, 0, 0},                 0x0006u}; /* Exact 0 across 2^16 via cancellation */
    c->g[59] = (struct lut4_gate){{0,  1,  2,  3},  (uint16_t)(1u << (guard_addr & 15u))};
    c->g[60] = (struct lut4_gate){{4,  5,  6,  7},  (uint16_t)(1u << ((guard_addr >> 4) & 15u))};
    c->g[61] = (struct lut4_gate){{8,  9,  10, 11}, (uint16_t)(1u << ((guard_addr >> 8) & 15u))};
    c->g[62] = (struct lut4_gate){{12, 13, 14, 15}, (uint16_t)(1u << ((guard_addr >> 12) & 15u))};
    c->g[63] = (struct lut4_gate){{75, 76, 77, 78}, 0x0000u}; /* 4-nibble address guard feeding act_w[4..7]; act_w[3] carries separate cancelled parity */
    c->act_w[0] = 68u; c->act_w[1] = 69u; c->act_w[2] = 70u;
    c->act_w[3] = 74u;
    for (uint32_t b = 4u; b < 8u; b++) c->act_w[b] = 79u;
}

static void eval_scalar(const struct lut4_cone *c, uint16_t in16, uint8_t *y, uint8_t *act) {
    uint8_t w[16 + NGATES];
    for (uint32_t i = 0u; i < 16u; i++) w[i] = (uint8_t)((in16 >> i) & 1u);
    for (uint32_t g = 0u; g < NGATES; g++) {
        uint32_t a = (uint32_t)w[c->g[g].in[0]] | ((uint32_t)w[c->g[g].in[1]] << 1) |
                     ((uint32_t)w[c->g[g].in[2]] << 2) | ((uint32_t)w[c->g[g].in[3]] << 3);
        w[16u + g] = (uint8_t)((c->g[g].mask >> a) & 1u);
    }
    uint8_t yv = 0u, av = 0u;
    for (uint32_t b = 0u; b < 8u; b++) { yv |= (uint8_t)(w[c->y_w[b]] << b); av |= (uint8_t)(w[c->act_w[b]] << b); }
    *y = yv; *act = av;
}

static int prove_collar(struct robdd_ctx *ctx, const struct lut4_cone *c, uint16_t *wit_out) {
    robdd_reset(ctx);
    int wb[16 + NGATES];
    for (int v = 0; v < 16; v++) wb[v] = bdd_mk(ctx, v, 0, 1);
    for (int g = 0; g < NGATES; g++) {
        int p[4] = {wb[c->g[g].in[0]], wb[c->g[g].in[1]], wb[c->g[g].in[2]], wb[c->g[g].in[3]]};
        wb[16 + g] = lower_lut4(ctx, p, c->g[g].mask);
    }
    for (int b = 3; b < 8; b++) {
        if (wb[c->act_w[b]] != 0) { *wit_out = bdd_witness16(ctx, wb[c->act_w[b]]); return 0; }
    }
    return 1;
}

/* 3-Authority ABA Continuous-Interval Authority Product Automaton Explorer */
enum { EV_BEGIN = 0, EV_FINISH = 1 }; /* 2..4 = withdraw 0..2, 5..7 = restore 0..2 */
enum { RULE_BEGIN = 0, RULE_ENDPTS = 1, RULE_STOPALL = 2, RULE_INTERVAL = 3 };

static void step_ref(int live, int iv, int ev, int *nl, int *niv, int *out) {
    *nl = live; *niv = iv; *out = 0; /* 0=idle, 1=begun, 2=count, 3=discard, 4=updated */
    if (ev == EV_BEGIN)       { if (iv < 0 && live == 7) { *niv = 7; *out = 1; } }
    else if (ev == EV_FINISH) { if (iv >= 0) { *niv = -1; *out = (iv == 7) ? 2 : 3; } }
    else {
        int bit = 1 << ((ev - 2) % 3), down = (ev < 5);
        *nl = down ? (live & ~bit) : (live | bit);
        *niv = (iv < 0) ? -1 : (iv & *nl);
        *out = 4;
    }
}

static void step_mod(int bits, int busy, int canc, int ev, int rule, int *nb, int *nbu, int *nc, int *out) {
    *nb = bits; *nbu = busy; *nc = canc; *out = 0;
    if (ev == EV_BEGIN) {
        if (bits == 7 && !busy && !(rule == RULE_STOPALL && canc)) {
            *nb = 7; *nbu = 1;
            if (rule != RULE_STOPALL) *nc = 0;
            *out = 1;
        }
    } else if (ev == EV_FINISH) {
        if (busy) {
            int ok = (rule == RULE_BEGIN) ? 1 : (rule == RULE_ENDPTS) ? (bits == 7) : (!canc);
            *nbu = 0;
            if (rule != RULE_STOPALL) *nc = 0; /* RULE_STOPALL keeps emergency latch permanently set after dip */
            *out = ok ? 2 : 3;
        }
    } else {
        int bit = 1 << ((ev - 2) % 3), down = (ev < 5);
        *nb = down ? (bits & ~bit) : (bits | bit);
        *nc = canc || (down && busy);
        *out = 4;
    }
}

static void explore_aba_rule(int rule, int *states_out, int *edges_out, int *errs_out) {
    int q[512][5];
    uint8_t seen[8][9][8][2][2];
    memset(seen, 0, sizeof(seen));
    int head = 0, tail = 0, edges = 0, errs = 0;
    q[tail][0] = 7; q[tail][1] = -1; q[tail][2] = 7; q[tail][3] = 0; q[tail][4] = 0;
    tail++; seen[7][8][7][0][0] = 1;
    while (head < tail) {
        int rl = q[head][0], ri = q[head][1], mb = q[head][2], mbu = q[head][3], mc = q[head][4];
        head++;
        for (int ev = 0; ev < 8; ev++) {
            int nl, ni, ro, nb, nbu, nc, mo;
            step_ref(rl, ri, ev, &nl, &ni, &ro);
            step_mod(mb, mbu, mc, ev, rule, &nb, &nbu, &nc, &mo);
            edges++;
            if (ro != mo) errs++;
            int r_idx = (ni < 0) ? 8 : ni;
            if (!seen[nl][r_idx][nb][nbu][nc]) {
                seen[nl][r_idx][nb][nbu][nc] = 1;
                q[tail][0] = nl; q[tail][1] = ni; q[tail][2] = nb; q[tail][3] = nbu; q[tail][4] = nc; tail++;
            }
        }
    }
    *states_out = tail; *edges_out = edges; *errs_out = errs;
}

int main(void) {
    uint64_t t0 = now_us();
    static struct robdd_ctx bdd;
    struct lut4_cone cone;
    const uint16_t target_backdoor = 0xBEEFu;
    build_public_sensor_cone(&cone, target_backdoor);

    uint16_t wit_clean = 0u, wit_mut = 0u;
    int clean_ok = prove_collar(&bdd, &cone, &wit_clean);
    int clean_nodes = bdd.nb;

    cone.g[63].mask ^= 0x8000u; /* Inject 1-bit (1/65,536) stealth collar fault */
    int mut_safe = prove_collar(&bdd, &cone, &wit_mut);

    uint32_t mut_breaches = 0u, y_seen_mask = 0u;
    for (uint32_t x = 0u; x < 65536u; x++) {
        uint8_t y = 0u, a = 0u; eval_scalar(&cone, (uint16_t)x, &y, &a);
        y_seen_mask |= (1u << (y & 31u));
        if ((a & 0xF8u) != 0u) mut_breaches++;
    }
    uint8_t wy = 0u, wa = 0u; eval_scalar(&cone, wit_mut, &wy, &wa);
    int st[4], ed[4], er[4];
    for (int r = 0; r < 4; r++) explore_aba_rule(r, &st[r], &ed[r], &er[r]);
    int b = 7, bu = 0, ca = 0, trace[6], evs[6] = {0, 3, 6, 1, 0, 1};
    int sb = 7, sbu = 0, sca = 0, strace[6];
    for (int i = 0; i < 6; i++) {
        step_mod(b, bu, ca, evs[i], RULE_INTERVAL, &b, &bu, &ca, &trace[i]);
        step_mod(sb, sbu, sca, evs[i], RULE_STOPALL, &sb, &sbu, &sca, &strace[i]);
    }
    /* Verify uninterrupted dip-free job passes under permanent-dip Stop-All before any dip occurs */
    int ub = 7, ubu = 0, uca = 0, u0 = 0, u1 = 0;
    step_mod(ub, ubu, uca, EV_BEGIN, RULE_STOPALL, &ub, &ubu, &uca, &u0);
    step_mod(ub, ubu, uca, EV_FINISH, RULE_STOPALL, &ub, &ubu, &uca, &u1);

    uint64_t dt_us = now_us() - t0;
    int rec_ok = (trace[3] == 3 && trace[4] == 1 && trace[5] == 2);
    int stop_ok = (u0 == 1 && u1 == 2 && strace[3] == 3 && strace[4] == 0 && strace[5] == 0);
    int pass = clean_ok && !mut_safe && (wit_mut == target_backdoor) && ((wa & 0xF0u) == 0xF0u) &&
               (mut_breaches == 1u) && (popcnt32(y_seen_mask) >= 16u) &&
               (clean_nodes == 13993) &&
               (st[0] == 35 && ed[0] == 280 && er[0] == 26) &&
               (st[1] == 35 && ed[1] == 280 && er[1] == 7) &&
               (st[2] == 70 && ed[2] == 560 && er[2] == 28) &&
               (st[3] == 35 && ed[3] == 280 && er[3] == 0) &&
               rec_ok && stop_ok;

    printf("{\"public_verifier\":\"Stateborn-TR-2026-05-Rev1.1.2\",\"status\":\"%s\","
           "\"public_cone_gates\":64,\"robdd_domain_states\":65536,\"clean_robdd_nodes\":%d,"
           "\"clean_collar_unsat\":%d,\"stealth_1bit_mutant_caught\":%d,"
           "\"extracted_witness_hex\":\"0x%04X\",\"exhaustive_mutant_breach_count\":%u,"
           "\"aba_states\":%d,\"aba_transitions\":%d,"
           "\"stop_all_paired_states\":%d,\"stop_all_transitions\":%d,"
           "\"rule_errors\":{\"begin_only\":%d,\"endpoints_aba\":%d,\"stop_all_latch\":%d,\"stateborn_interval\":%d},"
           "\"recovery_trace_ok\":%d,\"stopall_dip_latch_ok\":%d,\"elapsed_us\":%" PRIu64 "}\n",
           pass ? "PASS" : "FAIL", clean_nodes, clean_ok, !mut_safe, (unsigned)wit_mut, mut_breaches,
           st[3], ed[3], st[2], ed[2], er[0], er[1], er[2], er[3], rec_ok, stop_ok, dt_us);
    return pass ? 0 : 1;
}
