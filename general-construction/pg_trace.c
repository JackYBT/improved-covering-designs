/* pg_trace.c — Deterministic Projective Hyperplane-Section Covering Generator
 * Build (macOS / Linux):
 *   cc -O3 gen/pg_trace.c -o gen/pg_trace
 *
 * Usage:
 *   pg_trace <kit_dir> <v> <k> <t> poly <q> <r> <e1> <e2> <ord> [prune]
 *   pg_trace <kit_dir> <v> <k> <t> ag2 <mode> [prune]
 *   pg_trace <kit_dir> <v> <k> <t> singer <q> <mode> [prune]
 *   pg_trace <kit_dir> <v> <k> <t> stride <q> <step> [prune]
 *   pg_trace <kit_dir> <v> <k> <t> cyclic <q> <hmask> <ext> [prune]
 *   pg_trace <kit_dir> <v> <k> <t> lexcap <q> <singer> [prune]
 *   pg_trace <kit_dir> <v> <k> <t> ag <q> <r> [prune]
 *
 * Writes 1-based blocks (k sorted integers per line) to stdout.
 * Optional final argument `prune` (1) runs a deterministic redundancy-dropping pass
 * that tests blocks in ascending order of original hyperplane-section size and drops
 * any block whose t-subsets are all covered by remaining blocks.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>

/* ---------------- GF(q) arithmetic for q in {2,3,4,5,7,8,9} ---------------- */
static int add_tbl[10][10], mul_tbl[10][10], neg_tbl[10], inv_tbl[10];

static void init_gf(int q) {
    memset(add_tbl, 0, sizeof(add_tbl));
    memset(mul_tbl, 0, sizeof(mul_tbl));
    memset(neg_tbl, 0, sizeof(neg_tbl));
    memset(inv_tbl, 0, sizeof(inv_tbl));
    if (q == 2 || q == 3 || q == 5 || q == 7) {
        for (int a = 0; a < q; a++) {
            neg_tbl[a] = (q - a) % q;
            for (int b = 0; b < q; b++) {
                add_tbl[a][b] = (a + b) % q;
                mul_tbl[a][b] = (a * b) % q;
            }
        }
    } else if (q == 4) {
        static const int m4[4][4] = {{0,0,0,0},{0,1,2,3},{0,2,3,1},{0,3,1,2}};
        for (int a = 0; a < 4; a++) {
            neg_tbl[a] = a;
            for (int b = 0; b < 4; b++) { add_tbl[a][b] = a ^ b; mul_tbl[a][b] = m4[a][b]; }
        }
    } else if (q == 8) {
        for (int a = 0; a < 8; a++) {
            neg_tbl[a] = a;
            for (int b = 0; b < 8; b++) {
                add_tbl[a][b] = a ^ b;
                int r = 0, aa = a, bb = b;
                while (bb) { if (bb & 1) r ^= aa; aa <<= 1; if (aa & 8) aa ^= 0b1011; bb >>= 1; }
                mul_tbl[a][b] = r;
            }
        }
    } else if (q == 9) {
        for (int a = 0; a < 9; a++) {
            int a0 = a % 3, a1 = a / 3;
            neg_tbl[a] = ((3 - a0) % 3) + 3 * ((3 - a1) % 3);
            for (int b = 0; b < 9; b++) {
                int b0 = b % 3, b1 = b / 3;
                add_tbl[a][b] = ((a0 + b0) % 3) + 3 * ((a1 + b1) % 3);
                mul_tbl[a][b] = ((a0*b0 - a1*b1 + 9) % 3) + 3 * ((a0*b1 + a1*b0) % 3);
            }
        }
    }
    for (int a = 1; a < q; a++)
        for (int b = 1; b < q; b++)
            if (mul_tbl[a][b] == 1) inv_tbl[a] = b;
}

static void poly_mul_mod(const int *a, const int *b, const int *modc, int m, int q, int *out) {
    int tmp[32];
    memset(tmp, 0, sizeof(int) * 2 * m);
    for (int i = 0; i < m; i++) if (a[i])
        for (int j = 0; j < m; j++) if (b[j])
            tmp[i+j] = add_tbl[tmp[i+j]][mul_tbl[a[i]][b[j]]];
    for (int d = 2*m - 1; d >= m; d--) {
        int c = tmp[d];
        if (c) {
            tmp[d] = 0;
            for (int i = 0; i < m; i++) if (modc[i])
                tmp[d - m + i] = add_tbl[tmp[d - m + i]][neg_tbl[mul_tbl[c][modc[i]]]];
        }
    }
    memcpy(out, tmp, sizeof(int) * m);
}

static void poly_pow_base(const int *base0, long long exp, const int *modc, int m, int q, int *res) {
    int base[16], tmp[16];
    memset(res, 0, sizeof(int)*m); res[0] = 1;
    memcpy(base, base0, sizeof(int)*m);
    while (exp > 0) {
        if (exp & 1) { poly_mul_mod(res, base, modc, m, q, tmp); memcpy(res, tmp, sizeof(int)*m); }
        poly_mul_mod(base, base, modc, m, q, tmp); memcpy(base, tmp, sizeof(int)*m);
        exp >>= 1;
    }
}

static int find_prim_poly(int q, int m, int *modc) {
    long long ord = 1;
    for (int i = 0; i < m; i++) ord *= q;
    ord -= 1;
    long long primes[32]; int np = 0;
    long long n = ord;
    for (long long d = 2; d * d <= n; d++) {
        if (n % d == 0) { primes[np++] = d; while (n % d == 0) n /= d; }
    }
    if (n > 1) primes[np++] = n;
    int one[16], xpoly[16], res[16];
    memset(one, 0, sizeof(one)); one[0] = 1;
    memset(xpoly, 0, sizeof(xpoly)); xpoly[1] = 1;
    long long total = 1;
    for (int i = 0; i < m; i++) total *= q;
    for (long long mask = 1; mask < total; mask++) {
        long long x = mask;
        for (int i = 0; i < m; i++) { modc[i] = (int)(x % q); x /= q; }
        if (modc[0] == 0) continue;
        poly_pow_base(xpoly, ord, modc, m, q, res);
        if (memcmp(res, one, sizeof(int)*m) != 0) continue;
        int ok = 1;
        for (int p = 0; p < np; p++) {
            poly_pow_base(xpoly, ord / primes[p], modc, m, q, res);
            if (memcmp(res, one, sizeof(int)*m) == 0) { ok = 0; break; }
        }
        if (ok) return 1;
    }
    return 0;
}

static void normalize_pt(int *v, int m, int q) {
    for (int i = 0; i < m; i++) {
        if (v[i] != 0) {
            int f = inv_tbl[v[i]];
            if (f != 1) for (int j = i; j < m; j++) v[j] = mul_tbl[v[j]][f];
            return;
        }
    }
}

/* ---------------- Recursive kit + trivial/Turan/Pascal sub-covering builder ---------------- */
enum {
    SRC_NONE = 0,
    SRC_TRIV_ONE,     /* t==0 or k==s */
    SRC_TRIV_T1,      /* t==1 */
    SRC_TRIV_KM1,     /* k==s-1 */
    SRC_TRIV_KM2,     /* k==s-2 (Turan) */
    SRC_KIT,          /* kit file */
    SRC_DELPT,        /* from (s+1, k, t) */
    SRC_PADK,         /* from (s, k-1, t) */
    SRC_ADD11,        /* from (s-1, k-1, t) */
    SRC_PASCAL,       /* from (s-1, k, t) + (s-1, k-1, t-1) */
    SRC_BLOWUP        /* uniform blowup from (s0, k0, t) * mul */
};

typedef struct {
    int nblocks;
    int k;
    uint8_t *data; /* nblocks * k entries, 0-based sorted */
} Design;

static int dp_cost[100][26][9];
static uint8_t dp_src[100][26][9];
static uint8_t dp_param[100][26][9]; /* mul for SRC_BLOWUP */
static char kit_path[100][26][9][512];
static Design *design_cache[100][26][9];

static int count_lines(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    int n = 0;
    char buf[1024];
    while (fgets(buf, sizeof(buf), f)) {
        char *p = buf;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p) n++;
    }
    fclose(f);
    return n;
}

static void init_subcover_dp(const char *kit_dir) {
    for (int s = 0; s < 100; s++)
        for (int kk = 0; kk < 26; kk++)
            for (int tt = 0; tt < 9; tt++) {
                dp_cost[s][kk][tt] = 100000000;
                dp_src[s][kk][tt] = SRC_NONE;
                kit_path[s][kk][tt][0] = '\0';
                design_cache[s][kk][tt] = NULL;
            }

    for (int s = 1; s < 100; s++) {
        for (int kk = 0; kk < 26 && kk <= s; kk++) {
            for (int tt = 0; tt < 9 && tt <= kk; tt++) {
                if (tt == 0 || kk == s) {
                    dp_cost[s][kk][tt] = 1; dp_src[s][kk][tt] = SRC_TRIV_ONE;
                } else if (tt == 1) {
                    dp_cost[s][kk][tt] = (s + kk - 1) / kk; dp_src[s][kk][tt] = SRC_TRIV_T1;
                } else if (kk == s - 1) {
                    dp_cost[s][kk][tt] = tt + 1; dp_src[s][kk][tt] = SRC_TRIV_KM1;
                } else if (kk == s - 2) {
                    int p = s - tt - 1;
                    int c = (p <= 0) ? 1 : ((s % p) * ((s/p + 1) * (s/p) / 2) + (p - s % p) * ((s/p) * (s/p - 1) / 2));
                    dp_cost[s][kk][tt] = c; dp_src[s][kk][tt] = SRC_TRIV_KM2;
                }
            }
        }
    }

    /* Scan archive_designs and published */
    char dirpath[512];
    snprintf(dirpath, sizeof(dirpath), "%s/archive_designs", kit_dir);
    DIR *d = opendir(dirpath);
    if (d) {
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            int v, k, t;
            if (sscanf(ent->d_name, "C_%d_%d_%d.txt", &v, &k, &t) == 3) {
                if (v < 100 && k < 26 && t < 9) {
                    char fp[512];
                    snprintf(fp, sizeof(fp), "%s/%s", dirpath, ent->d_name);
                    int n = count_lines(fp);
                    if (n > 0 && n < dp_cost[v][k][t]) {
                        dp_cost[v][k][t] = n;
                        dp_src[v][k][t] = SRC_KIT;
                        strncpy(kit_path[v][k][t], fp, 511);
                    }
                }
            }
        }
        closedir(d);
    }
    snprintf(dirpath, sizeof(dirpath), "%s/published", kit_dir);
    d = opendir(dirpath);
    if (d) {
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            int v, k, t, n;
            if (sscanf(ent->d_name, "C_%d_%d_%d__%d.txt", &v, &k, &t, &n) == 4) {
                if (v < 100 && k < 26 && t < 9 && n > 0 && n < dp_cost[v][k][t]) {
                    char fp[512];
                    snprintf(fp, sizeof(fp), "%s/%s", dirpath, ent->d_name);
                    dp_cost[v][k][t] = n;
                    dp_src[v][k][t] = SRC_KIT;
                    strncpy(kit_path[v][k][t], fp, 511);
                }
            }
        }
        closedir(d);
    }

    /* Fixed-point DP propagation (identical to scanner, strictly acyclic via decreasing cost) */
    for (int pass = 0; pass < 4; pass++) {
        for (int s0 = 2; s0 < 50; s0++)
            for (int k0 = 1; k0 <= 12 && k0 <= s0; k0++)
                for (int tt = 2; tt < 9 && tt <= k0; tt++)
                    if (dp_cost[s0][k0][tt] < 100000000)
                        for (int mul = 2; mul * k0 < 26; mul++) {
                            int s1 = mul * s0; if (s1 > 99) s1 = 99;
                            int k1 = mul * k0;
                            if (dp_cost[s0][k0][tt] < dp_cost[s1][k1][tt]) {
                                dp_cost[s1][k1][tt] = dp_cost[s0][k0][tt];
                                dp_src[s1][k1][tt] = SRC_BLOWUP;
                                dp_param[s1][k1][tt] = (uint8_t)mul;
                            }
                        }
        for (int s = 2; s < 100; s++) {
            for (int kk = 1; kk < 26 && kk <= s; kk++) {
                for (int tt = 1; tt < 9 && tt <= kk; tt++) {
                    if (s + 1 < 100 && dp_cost[s+1][kk][tt] < dp_cost[s][kk][tt]) {
                        dp_cost[s][kk][tt] = dp_cost[s+1][kk][tt];
                        dp_src[s][kk][tt] = SRC_DELPT;
                    }
                    if (kk > tt && dp_cost[s][kk-1][tt] < dp_cost[s][kk][tt]) {
                        dp_cost[s][kk][tt] = dp_cost[s][kk-1][tt];
                        dp_src[s][kk][tt] = SRC_PADK;
                    }
                    if (s > 1 && kk > 1 && dp_cost[s-1][kk-1][tt] < dp_cost[s][kk][tt]) {
                        dp_cost[s][kk][tt] = dp_cost[s-1][kk-1][tt];
                        dp_src[s][kk][tt] = SRC_ADD11;
                    }
                    int pas = dp_cost[s-1][kk][tt] + dp_cost[s-1][kk-1][tt-1];
                    if (pas < dp_cost[s][kk][tt]) {
                        dp_cost[s][kk][tt] = pas;
                        dp_src[s][kk][tt] = SRC_PASCAL;
                    }
                }
            }
        }
    }
}

static void sort_u8(uint8_t *a, int n) {
    for (int i = 1; i < n; i++) {
        uint8_t x = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > x) { a[j+1] = a[j]; j--; }
        a[j+1] = x;
    }
}

static Design *get_subcover(int s, int k, int t) {
    if (design_cache[s][k][t]) return design_cache[s][k][t];
    uint8_t src = dp_src[s][k][t];
    int nb = dp_cost[s][k][t];
    if (src == SRC_NONE || nb >= 100000000) {
        fprintf(stderr, "ERROR: no subcover for (%d,%d,%d)\n", s, k, t);
        exit(1);
    }
    Design *D = (Design *)malloc(sizeof(Design));
    D->k = k;

    if (src == SRC_TRIV_ONE) {
        D->nblocks = 1;
        D->data = (uint8_t *)malloc(k);
        for (int i = 0; i < k; i++) D->data[i] = (uint8_t)i;
    } else if (src == SRC_TRIV_T1) {
        D->nblocks = (s + k - 1) / k;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        for (int b = 0; b < D->nblocks; b++) {
            int start = b * k;
            if (start + k > s) start = s - k;
            for (int i = 0; i < k; i++) D->data[b * k + i] = (uint8_t)(start + i);
        }
    } else if (src == SRC_TRIV_KM1) {
        D->nblocks = t + 1;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        for (int b = 0; b <= t; b++) {
            int p = 0;
            for (int i = 0; i < s; i++) if (i != b) D->data[b * k + p++] = (uint8_t)i;
        }
    } else if (src == SRC_TRIV_KM2) {
        int p = s - t - 1;
        if (p <= 0) {
            D->nblocks = 1;
            D->data = (uint8_t *)malloc(k);
            for (int i = 0; i < k; i++) D->data[i] = (uint8_t)i;
        } else {
            D->nblocks = nb;
            D->data = (uint8_t *)malloc((size_t)nb * k);
            int idx = 0, cur = 0;
            int q = s / p, r = s % p;
            for (int g = 0; g < p; g++) {
                int sz = q + (g < r ? 1 : 0);
                for (int a = 0; a < sz; a++) {
                    for (int b = a + 1; b < sz; b++) {
                        int pa = cur + a, pb = cur + b, pos = 0;
                        for (int x = 0; x < s; x++)
                            if (x != pa && x != pb) D->data[idx * k + pos++] = (uint8_t)x;
                        idx++;
                    }
                }
                cur += sz;
            }
            D->nblocks = idx;
        }
    } else if (src == SRC_KIT) {
        FILE *f = fopen(kit_path[s][k][t], "r");
        if (!f) { fprintf(stderr, "Cannot open %s\n", kit_path[s][k][t]); exit(1); }
        D->nblocks = nb;
        D->data = (uint8_t *)malloc((size_t)nb * k);
        int idx = 0;
        char buf[1024];
        while (fgets(buf, sizeof(buf), f)) {
            int vals[32], nv = 0;
            char *p = buf;
            while (*p) {
                while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
                if (!*p) break;
                vals[nv++] = (int)strtol(p, &p, 10);
            }
            if (nv == k) {
                for (int i = 0; i < k; i++) D->data[idx * k + i] = (uint8_t)(vals[i] - 1);
                sort_u8(&D->data[idx * k], k);
                idx++;
            }
        }
        fclose(f);
        D->nblocks = idx;
    } else if (src == SRC_DELPT) {
        Design *P = get_subcover(s + 1, k, t);
        D->nblocks = P->nblocks;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        for (int b = 0; b < P->nblocks; b++) {
            uint8_t *dst = &D->data[b * k];
            uint8_t *srcb = &P->data[b * k];
            int has_s = 0;
            uint8_t used[100] = {0};
            int pos = 0;
            for (int i = 0; i < k; i++) {
                if (srcb[i] == s) has_s = 1;
                else { dst[pos++] = srcb[i]; used[srcb[i]] = 1; }
            }
            if (has_s) {
                for (int x = 0; x < s; x++) if (!used[x]) { dst[pos++] = (uint8_t)x; break; }
            }
            sort_u8(dst, k);
        }
    } else if (src == SRC_PADK) {
        Design *P = get_subcover(s, k - 1, t);
        D->nblocks = P->nblocks;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        for (int b = 0; b < P->nblocks; b++) {
            uint8_t *dst = &D->data[b * k];
            uint8_t *srcb = &P->data[b * (k - 1)];
            uint8_t used[100] = {0};
            for (int i = 0; i < k - 1; i++) { dst[i] = srcb[i]; used[srcb[i]] = 1; }
            for (int x = 0; x < s; x++) if (!used[x]) { dst[k - 1] = (uint8_t)x; break; }
            sort_u8(dst, k);
        }
    } else if (src == SRC_ADD11) {
        Design *P = get_subcover(s - 1, k - 1, t);
        D->nblocks = P->nblocks;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        for (int b = 0; b < P->nblocks; b++) {
            uint8_t *dst = &D->data[b * k];
            uint8_t *srcb = &P->data[b * (k - 1)];
            for (int i = 0; i < k - 1; i++) dst[i] = srcb[i];
            dst[k - 1] = (uint8_t)(s - 1);
            sort_u8(dst, k);
        }
    } else if (src == SRC_PASCAL) {
        Design *A = get_subcover(s - 1, k, t);
        Design *B = get_subcover(s - 1, k - 1, t - 1);
        D->nblocks = A->nblocks + B->nblocks;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        memcpy(D->data, A->data, (size_t)A->nblocks * k);
        for (int b = 0; b < B->nblocks; b++) {
            uint8_t *dst = &D->data[(A->nblocks + b) * k];
            uint8_t *srcb = &B->data[b * (k - 1)];
            for (int i = 0; i < k - 1; i++) dst[i] = srcb[i];
            dst[k - 1] = (uint8_t)(s - 1);
            sort_u8(dst, k);
        }
    } else if (src == SRC_BLOWUP) {
        int mul = dp_param[s][k][t];
        int k0 = k / mul;
        int s0 = (s + mul - 1) / mul;
        Design *P = get_subcover(s0, k0, t);
        D->nblocks = P->nblocks;
        D->data = (uint8_t *)malloc((size_t)D->nblocks * k);
        for (int b = 0; b < P->nblocks; b++) {
            uint8_t *dst = &D->data[b * k];
            uint8_t *srcb = &P->data[b * k0];
            uint8_t used[100] = {0};
            int pos = 0;
            for (int i = 0; i < k0; i++) {
                for (int c = 0; c < mul; c++) {
                    int pt = srcb[i] * mul + c;
                    if (pt < s) { dst[pos++] = (uint8_t)pt; used[pt] = 1; }
                }
            }
            for (int x = 0; x < s && pos < k; x++) if (!used[x]) { dst[pos++] = (uint8_t)x; used[x] = 1; }
            sort_u8(dst, k);
        }
    }
    design_cache[s][k][t] = D;
    return D;
}

/* ---------------- Block collection, deduplication, and deterministic pruning ---------------- */
typedef struct {
    uint8_t pts[26];
    uint8_t orig_sz; /* original hyperplane intersection size (for pruning order) */
} Block;

static int g_k = 0;

static int cmp_block_lex(const void *pa, const void *pb) {
    const Block *a = (const Block *)pa;
    const Block *b = (const Block *)pb;
    int c = memcmp(a->pts, b->pts, g_k);
    if (c != 0) return c;
    return (int)b->orig_sz - (int)a->orig_sz; /* keep larger orig_sz when deduplicating */
}

static int cmp_block_prune_order(const void *pa, const void *pb) {
    const Block *a = (const Block *)pa;
    const Block *b = (const Block *)pb;
    /* Sort by DECREASING orig_sz so we test SMALLEST orig_sz for deletion first! */
    if (a->orig_sz != b->orig_sz) return (int)b->orig_sz - (int)a->orig_sz;
    return memcmp(a->pts, b->pts, g_k);
}

/* Colex ranking for fast deterministic redundancy drop */
static int64_t binom_tbl[100][10];

static void init_binom(int v, int t) {
    for (int i = 0; i <= v; i++) {
        binom_tbl[i][0] = 1;
        for (int j = 1; j <= t; j++) {
            if (j > i) binom_tbl[i][j] = 0;
            else binom_tbl[i][j] = binom_tbl[i-1][j-1] + binom_tbl[i-1][j];
        }
    }
}

/* Add delta (+1 or -1) to cnt[] for every t-subset of block b[0..k-1] */
static void update_block_cnt(const uint8_t *b, int k, int t, uint16_t *cnt, int delta) {
    /* Iterative combination enumeration with incremental colex rank */
    int idx[10];
    int64_t rnk[10];
    for (int i = 0; i < t; i++) {
        idx[i] = i;
        rnk[i] = (i == 0 ? 0 : rnk[i-1]) + binom_tbl[b[i]][i + 1];
    }
    while (1) {
        int64_t r = rnk[t - 1];
        if (delta > 0) {
            if (cnt[r] < 65535) cnt[r]++;
        } else {
            if (cnt[r] > 0) cnt[r]--;
        }
        int pos = t - 1;
        while (pos >= 0 && idx[pos] == k - t + pos) pos--;
        if (pos < 0) break;
        idx[pos]++;
        rnk[pos] = (pos == 0 ? 0 : rnk[pos-1]) + binom_tbl[b[idx[pos]]][pos + 1];
        for (int j = pos + 1; j < t; j++) {
            idx[j] = idx[j-1] + 1;
            rnk[j] = rnk[j-1] + binom_tbl[b[idx[j]]][j + 1];
        }
    }
}

/* Check if EVERY t-subset of block b has cnt[r] >= 2 (short-circuits immediately on cnt==1!) */
static int is_block_redundant(const uint8_t *b, int k, int t, const uint16_t *cnt) {
    int idx[10];
    int64_t rnk[10];
    for (int i = 0; i < t; i++) {
        idx[i] = i;
        rnk[i] = (i == 0 ? 0 : rnk[i-1]) + binom_tbl[b[i]][i + 1];
    }
    while (1) {
        if (cnt[rnk[t - 1]] < 2) return 0;
        int pos = t - 1;
        while (pos >= 0 && idx[pos] == k - t + pos) pos--;
        if (pos < 0) break;
        idx[pos]++;
        rnk[pos] = (pos == 0 ? 0 : rnk[pos-1]) + binom_tbl[b[idx[pos]]][pos + 1];
        for (int j = pos + 1; j < t; j++) {
            idx[j] = idx[j-1] + 1;
            rnk[j] = rnk[j-1] + binom_tbl[b[idx[j]]][j + 1];
        }
    }
    return 1;
}

/* ---------------- Point-set generators in PG(t, q) ---------------- */
static void gen_points_ag2(int v, int m, int mode, uint8_t pts[][10]) {
    init_gf(2);
    int t = m - 1;
    int modc[16], cur[16], xpoly[16], tmp[16];
    if (mode == 1) {
        find_prim_poly(2, t, modc);
        memset(cur, 0, sizeof(cur)); cur[0] = 1;
        memset(xpoly, 0, sizeof(xpoly)); xpoly[1] = 1;
    }
    for (int i = 0; i < v; i++) {
        pts[i][0] = 1;
        if (mode == 0) {
            for (int j = 0; j < t; j++) pts[i][1 + j] = (uint8_t)((i >> j) & 1);
        } else if (mode == 1) {
            if (i == 0) {
                for (int j = 0; j < t; j++) pts[i][1 + j] = 0;
            } else {
                for (int j = 0; j < t; j++) pts[i][1 + j] = (uint8_t)cur[j];
                poly_mul_mod(cur, xpoly, modc, t, 2, tmp);
                memcpy(cur, tmp, sizeof(int) * t);
            }
        } else if (mode == 2) {
            int rev = 0;
            for (int b = 0; b < t; b++) if ((i >> b) & 1) rev |= (1 << (t - 1 - b));
            for (int j = 0; j < t; j++) pts[i][1 + j] = (uint8_t)((rev >> j) & 1);
        } else if (mode == 3) {
            int g = i ^ (i >> 1), rev = 0;
            for (int b = 0; b < t; b++) if ((g >> b) & 1) rev |= (1 << (t - 1 - b));
            for (int j = 0; j < t; j++) pts[i][1 + j] = (uint8_t)((rev >> j) & 1);
        }
    }
}

static void gen_points_ag(int v, int q, int r, uint8_t pts[][10]) {
    init_gf(q);
    for (int i = 0; i < v; i++) {
        pts[i][0] = 1;
        int x = i;
        for (int j = 0; j < r; j++) { pts[i][1 + j] = (uint8_t)(x % q); x /= q; }
    }
}

static void gen_points_poly(int v, int m, int q, int r, int exp1, int exp2, int ord_mode, uint8_t pts[][10]) {
    init_gf(q);
    int modc[16];
    if (!find_prim_poly(q, r, modc)) { fprintf(stderr, "No prim poly\n"); exit(1); }
    long long qr = 1; for (int i = 0; i < r; i++) qr *= q;
    int N_elem = (int)qr;
    int (*elems)[10] = calloc(N_elem, sizeof(int[10]));
    int (*e1)[10] = calloc(N_elem, sizeof(int[10]));
    int (*e2)[10] = calloc(N_elem, sizeof(int[10]));
    int cur[16], xpoly[16], tmp[16];
    memset(cur, 0, sizeof(cur)); cur[0] = 1;
    memset(xpoly, 0, sizeof(xpoly)); xpoly[1] = 1;
    for (int i = 1; i < N_elem; i++) {
        memcpy(elems[i], cur, sizeof(int) * r);
        if (exp1 > 0) poly_pow_base(cur, exp1, modc, r, q, e1[i]);
        if (exp2 > 0) poly_pow_base(cur, exp2, modc, r, q, e2[i]);
        poly_mul_mod(cur, xpoly, modc, r, q, tmp);
        memcpy(cur, tmp, sizeof(int) * r);
    }
    int *order = malloc(sizeof(int) * N_elem);
    int olen = 0;
    if (ord_mode == 0) {
        for (int i = 0; i < N_elem; i++) order[olen++] = i;
    } else if (ord_mode == 1) {
        for (int i = 0; i < N_elem; i++) if (elems[i][0] != 0) order[olen++] = i;
    } else if (ord_mode == 2) {
        for (int i = 0; i < N_elem; i++) if (elems[i][0] != 0 && (r < 2 || elems[i][1] != 0)) order[olen++] = i;
    } else if (ord_mode == 3) {
        for (int i = 1; i < N_elem; i++) order[olen++] = i;
    } else if (ord_mode == 4) {
        for (int i = 0; i < N_elem; i++) if (e1[i][0] != 0) order[olen++] = i;
    } else if (ord_mode == 5) {
        /* evenly spaced in multiplicative group */
        for (int i = 0; i < v; i++) order[olen++] = 1 + (int)(((long long)i * (N_elem - 1)) / v);
    }
    if (olen < v) { fprintf(stderr, "Not enough points (%d < %d)\n", olen, v); exit(1); }
    for (int i = 0; i < v; i++) {
        int idx = order[i];
        pts[i][0] = 1;
        for (int j = 0; j < r; j++) pts[i][1 + j] = (uint8_t)elems[idx][j];
        int pos = 1 + r;
        for (int j = 0; j < r && pos < m; j++) pts[i][pos++] = (uint8_t)e1[idx][j];
        for (int j = 0; j < r && pos < m; j++) pts[i][pos++] = (uint8_t)e2[idx][j];
    }
    free(elems); free(e1); free(e2); free(order);
}

static void gen_points_singer(int v, int m, int q, int mode, uint8_t pts[][10]) {
    init_gf(q);
    long long pw = 1; for (int i = 0; i < m; i++) pw *= q;
    long long N = (pw - 1) / (q - 1);
    int modc[16];
    if (!find_prim_poly(q, m, modc)) { fprintf(stderr, "No prim poly\n"); exit(1); }
    uint8_t (*allp)[10] = calloc(N, 10);
    int cur[16], xpoly[16], tmp[16];
    memset(cur, 0, sizeof(cur)); cur[0] = 1;
    memset(xpoly, 0, sizeof(xpoly)); xpoly[1] = 1;
    for (long long i = 0; i < N; i++) {
        for (int j = 0; j < m; j++) allp[i][j] = (uint8_t)cur[j];
        poly_mul_mod(cur, xpoly, modc, m, q, tmp);
        memcpy(cur, tmp, sizeof(int) * m);
    }
    for (int i = 0; i < v; i++) {
        long long idx = (mode == 0) ? i : ((long long)i * N) / v;
        memcpy(pts[i], allp[idx], 10);
    }
    free(allp);
}

static void gen_points_stride(int v, int m, int q, int step, uint8_t pts[][10]) {
    init_gf(q);
    long long pw = 1; for (int i = 0; i < m; i++) pw *= q;
    long long N = (pw - 1) / (q - 1);
    int modc[16];
    if (!find_prim_poly(q, m, modc)) { fprintf(stderr, "No prim poly\n"); exit(1); }
    uint8_t (*allp)[10] = calloc(N, 10);
    int cur[16], xpoly[16], tmp[16];
    memset(cur, 0, sizeof(cur)); cur[0] = 1;
    memset(xpoly, 0, sizeof(xpoly)); xpoly[1] = 1;
    for (long long i = 0; i < N; i++) {
        for (int j = 0; j < m; j++) allp[i][j] = (uint8_t)cur[j];
        poly_mul_mod(cur, xpoly, modc, m, q, tmp);
        memcpy(cur, tmp, sizeof(int) * m);
    }
    for (int i = 0; i < v; i++) {
        memcpy(pts[i], allp[((long long)i * step) % N], 10);
    }
    free(allp);
}

static void gen_points_cyclic(int v, int m, int q, long long hmask, int ext, uint8_t pts[][10]) {
    init_gf(q);
    int h[10];
    long long x = hmask;
    for (int i = 0; i < m; i++) { h[i] = (int)(x % q); x /= q; }
    int cur[10] = {0}; cur[0] = 1;
    int nbase = ext ? (v - 1) : v;
    for (int j = 0; j < nbase; j++) {
        for (int i = 0; i < m; i++) pts[j][i] = (uint8_t)cur[i];
        int nxt[10]; nxt[0] = 0;
        for (int i = 1; i < m; i++) nxt[i] = cur[i - 1];
        int top = cur[m - 1];
        if (top) for (int i = 0; i < m; i++) if (h[i]) nxt[i] = add_tbl[nxt[i]][neg_tbl[mul_tbl[top][h[i]]]];
        for (int i = 0; i < m; i++) cur[i] = nxt[i];
    }
    if (ext) {
        for (int i = 0; i < m; i++) {
            int s = 0;
            for (int j = 0; j < nbase; j++) s = add_tbl[s][pts[j][i]];
            pts[nbase][i] = (uint8_t)neg_tbl[s];
        }
    }
}

static void gen_points_lexcap(int v, int m, int q, int use_singer, uint8_t pts[][10]) {
    init_gf(q);
    long long pw[12]; pw[0] = 1;
    for (int i = 1; i <= m; i++) pw[i] = pw[i-1] * q;
    long long N = (pw[m] - 1) / (q - 1);
    uint8_t *forb = (uint8_t *)calloc(N, 1);
    long long off[12]; off[0] = 0;
    for (int p = 1; p < m; p++) off[p] = off[p-1] + pw[m - p];
    int modc[16], cur[16], xpoly[16], tmp[16];
    if (use_singer) {
        find_prim_poly(q, m, modc);
        memset(cur, 0, sizeof(cur)); cur[0] = 1;
        memset(xpoly, 0, sizeof(xpoly)); xpoly[1] = 1;
    }
    int cnt = 0;
    for (long long step = 0; step < N && cnt < v; step++) {
        int cand[10];
        if (use_singer) {
            memcpy(cand, cur, sizeof(int) * m);
            normalize_pt(cand, m, q);
            poly_mul_mod(cur, xpoly, modc, m, q, tmp);
            memcpy(cur, tmp, sizeof(int) * m);
        } else {
            int pos = 0;
            while (pos + 1 < m && step >= off[pos + 1]) pos++;
            long long rem = step - off[pos];
            for (int j = 0; j < pos; j++) cand[j] = 0;
            cand[pos] = 1;
            for (int j = m - 1; j > pos; j--) { cand[j] = (int)(rem % q); rem /= q; }
        }
        int pos = 0; while (cand[pos] == 0) pos++;
        long long cidx = off[pos], tv = 0;
        for (int j = pos + 1; j < m; j++) tv = tv * q + cand[j];
        cidx += tv;
        if (forb[cidx]) continue;
        for (int j = 0; j < m; j++) pts[cnt][j] = (uint8_t)cand[j];
        for (int prev = 0; prev < cnt; prev++) {
            for (int alpha = 1; alpha < q; alpha++) {
                int w[10];
                for (int j = 0; j < m; j++)
                    w[j] = add_tbl[pts[prev][j]][mul_tbl[alpha][cand[j]]];
                normalize_pt(w, m, q);
                int p2 = 0; while (w[p2] == 0) p2++;
                long long idx2 = off[p2], tv2 = 0;
                for (int j = p2 + 1; j < m; j++) tv2 = tv2 * q + w[j];
                forb[idx2 + tv2] = 1;
            }
        }
        forb[cidx] = 1;
        cnt++;
    }
    free(forb);
    if (cnt < v) { fprintf(stderr, "LexCap only got %d < %d points\n", cnt, v); exit(1); }
}

/* ---------------- Main ---------------- */
int main(int argc, char **argv) {
    if (argc < 6) {
        fprintf(stderr, "Usage: %s <kit_dir> <v> <k> <t> <family> [params...] [prune]\n", argv[0]);
        return 2;
    }
    const char *kit_dir = argv[1];
    int v = atoi(argv[2]);
    int k = atoi(argv[3]);
    int t = atoi(argv[4]);
    const char *fam = argv[5];
    int m = t + 1;
    g_k = k;

    uint8_t pts[100][10];
    int q = 2, prune = 0;

    if (strcmp(fam, "poly") == 0) {
        if (argc < 11) { fprintf(stderr, "poly needs q r e1 e2 ord [prune]\n"); return 2; }
        q = atoi(argv[6]);
        int r = atoi(argv[7]);
        int e1 = atoi(argv[8]);
        int e2 = atoi(argv[9]);
        int ord = atoi(argv[10]);
        if (argc >= 12) prune = atoi(argv[11]);
        gen_points_poly(v, m, q, r, e1, e2, ord, pts);
    } else if (strcmp(fam, "ag2") == 0) {
        q = 2;
        int mode = atoi(argv[6]);
        if (argc >= 8) prune = atoi(argv[7]);
        gen_points_ag2(v, m, mode, pts);
    } else if (strcmp(fam, "ag") == 0) {
        q = atoi(argv[6]);
        int r = atoi(argv[7]);
        if (argc >= 9) prune = atoi(argv[8]);
        gen_points_ag(v, q, r, pts);
    } else if (strcmp(fam, "singer") == 0) {
        q = atoi(argv[6]);
        int mode = atoi(argv[7]);
        if (argc >= 9) prune = atoi(argv[8]);
        gen_points_singer(v, m, q, mode, pts);
    } else if (strcmp(fam, "stride") == 0) {
        q = atoi(argv[6]);
        int step = atoi(argv[7]);
        if (argc >= 9) prune = atoi(argv[8]);
        gen_points_stride(v, m, q, step, pts);
    } else if (strcmp(fam, "cyclic") == 0) {
        q = atoi(argv[6]);
        long long hmask = atoll(argv[7]);
        int ext = atoi(argv[8]);
        if (argc >= 10) prune = atoi(argv[9]);
        gen_points_cyclic(v, m, q, hmask, ext, pts);
    } else if (strcmp(fam, "lexcap") == 0) {
        q = atoi(argv[6]);
        int use_singer = atoi(argv[7]);
        if (argc >= 9) prune = atoi(argv[8]);
        gen_points_lexcap(v, m, q, use_singer, pts);
    } else {
        fprintf(stderr, "Unknown family %s\n", fam);
        return 2;
    }

    init_subcover_dp(kit_dir);

    /* Collect all blocks from projective hyperplanes H in PG(m-1, q) */
    size_t cap = 4096, nblk = 0;
    Block *blocks = (Block *)malloc(cap * sizeof(Block));

    long long pw[12]; pw[0] = 1;
    for (int i = 1; i <= m; i++) pw[i] = pw[i-1] * q;

    uint8_t sec[100];
    int h[10];
    for (int pos = 0; pos < m; pos++) {
        long long ntail = pw[m - 1 - pos];
        for (long long idx = 0; idx < ntail; idx++) {
            long long x = idx;
            for (int j = 0; j < pos; j++) h[j] = 0;
            h[pos] = 1;
            for (int j = m - 1; j > pos; j--) { h[j] = (int)(x % q); x /= q; }

            int z = 0;
            for (int i = 0; i < v; i++) {
                int s = pts[i][pos];
                for (int j = pos + 1; j < m; j++) {
                    int hj = h[j];
                    if (hj && pts[i][j]) s = add_tbl[s][mul_tbl[hj][pts[i][j]]];
                }
                if (s == 0) sec[z++] = (uint8_t)i;
            }
            if (z < t) continue;

            if (z <= k) {
                if (nblk == cap) { cap *= 2; blocks = (Block *)realloc(blocks, cap * sizeof(Block)); }
                Block *B = &blocks[nblk++];
                B->orig_sz = (uint8_t)z;
                uint8_t used[100] = {0};
                for (int i = 0; i < z; i++) { B->pts[i] = sec[i]; used[sec[i]] = 1; }
                /* Deterministic cyclic padding starting after sec[z-1] */
                int cur = (sec[z - 1] + 1) % v;
                int p = z;
                while (p < k) {
                    if (!used[cur]) { B->pts[p++] = (uint8_t)cur; used[cur] = 1; }
                    cur = (cur + 1) % v;
                }
                sort_u8(B->pts, k);
            } else {
                Design *D = get_subcover(z, k, t);
                while (nblk + D->nblocks > cap) { cap *= 2; blocks = (Block *)realloc(blocks, cap * sizeof(Block)); }
                for (int bi = 0; bi < D->nblocks; bi++) {
                    Block *B = &blocks[nblk++];
                    B->orig_sz = (uint8_t)k; /* split blocks are full size k */
                    uint8_t *sb = &D->data[bi * k];
                    for (int i = 0; i < k; i++) B->pts[i] = sec[sb[i]];
                    sort_u8(B->pts, k);
                }
            }
        }
    }

    /* Deduplicate identical blocks deterministically */
    qsort(blocks, nblk, sizeof(Block), cmp_block_lex);
    size_t ublk = 0;
    for (size_t i = 0; i < nblk; i++) {
        if (ublk == 0 || memcmp(blocks[i].pts, blocks[ublk - 1].pts, k) != 0) {
            blocks[ublk++] = blocks[i];
        }
    }
    nblk = ublk;

    /* Optional deterministic redundancy drop */
    if (prune) {
        init_binom(v, t);
        int64_t total_t = binom_tbl[v][t];
        uint16_t *cnt = (uint16_t *)calloc((size_t)total_t, sizeof(uint16_t));
        if (!cnt) { fprintf(stderr, "OOM for prune (%lld)\n", (long long)total_t); return 1; }
        /* Sort by decreasing orig_sz so smallest sections are tested for deletion first */
        qsort(blocks, nblk, sizeof(Block), cmp_block_prune_order);
        for (size_t i = 0; i < nblk; i++) {
            update_block_cnt(blocks[i].pts, k, t, cnt, +1);
        }
        uint8_t *keep = (uint8_t *)malloc(nblk);
        memset(keep, 1, nblk);
        for (size_t ri = nblk; ri > 0; ri--) {
            size_t i = ri - 1;
            if (is_block_redundant(blocks[i].pts, k, t, cnt)) {
                update_block_cnt(blocks[i].pts, k, t, cnt, -1);
                keep[i] = 0;
            }
        }
        size_t w = 0;
        for (size_t i = 0; i < nblk; i++) if (keep[i]) blocks[w++] = blocks[i];
        nblk = w;
        free(keep);
        free(cnt);
        qsort(blocks, nblk, sizeof(Block), cmp_block_lex);
    }

    /* Output 1-based blocks */
    for (size_t i = 0; i < nblk; i++) {
        for (int j = 0; j < k; j++) {
            if (j) putchar(' ');
            printf("%d", (int)blocks[i].pts[j] + 1);
        }
        putchar('\n');
    }
    free(blocks);
    return 0;
}
