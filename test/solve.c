/* Pruefstand: Ist jedes Level mit der echten Spielphysik schaffbar?
 * Breitensuche ueber Ballzustaende; Eingabe je 4 Ticks gehalten.
 * Stachelkugeln werden nicht beachtet (die bewegen sich). */
#include "types.h"
#include "../GeoBounc/blogic.h"
#include "levels_gen.h"

typedef struct { sdword x, y; sword vx, vy; byte air; int parent; byte act; } St;
#define MAXST 4000000
static St *st;
static int nst;
#define HBITS 23
static uint64_t *hkey;
static byte origMap[MAX_ROWS][MAX_COLS];
static word origRings;
static const word acts[6] = { 0, IN_LEFT, IN_RIGHT, IN_JUMP, IN_LEFT | IN_JUMP, IN_RIGHT | IN_JUMP };

static uint64_t key(const St *s)
{
    uint64_t k = (uint64_t) ((s->x >> 5) & 0xfff);
    k = k << 12 | (uint64_t) ((s->y >> 5) & 0xfff);
    k = k << 8 | (uint64_t) ((s->vx / 4) & 0xff);
    k = k << 8 | (uint64_t) ((s->vy / 8) & 0xff);
    k = k << 4 | (s->air > 6 ? 6 : s->air);
    return k + 1;
}

static int seen(uint64_t k)
{
    uint64_t h = (k * 0x9E3779B97F4A7C15ULL) >> (64 - HBITS);
    while (hkey[h]) {
        if (hkey[h] == k) return 1;
        h = (h + 1) & ((1u << HBITS) - 1);
    }
    hkey[h] = k;
    return 0;
}

/* Breitensuche ab Zustand s0. Liefert Ereignis-Bits ueber alle Zustaende,
 * markiert erreichte Ringe in got[] (erster Zustand in ringSt[]). */
static word bfs(St s0, word doorOpen, byte got[MAX_ROWS][MAX_COLS], int *ringSt, int *doneSt)
{
    int head = 0, i, a, t;
    word all = 0;
    memset(hkey, 0, sizeof(uint64_t) << HBITS);
    nst = 0;
    st[nst] = s0; st[nst].parent = -1; nst++;
    seen(key(&s0));
    *doneSt = -1;
    while (head < nst) {
        St cur = st[head];
        for (a = 0; a < 6; a++) {
            word ev = 0, k;
            bx = cur.x; by = cur.y; bvx = cur.vx; bvy = cur.vy; bAir = cur.air;
            ringsLeft = doorOpen ? 0 : origRings;
            for (t = 0; t < 4 && !(ev & EV_DIE); t++) {
                nDirty = 0;
                ev |= StepBall(acts[a]);
                for (k = 0; k < nDirty; k++) {
                    byte c = dirtyC[k], r = dirtyR[k];
                    if (origMap[r][c] == T_RING && !got[r][c]) { got[r][c] = 1; ringSt[r * MAX_COLS + c] = nst; }
                    gMap[r][c] = origMap[r][c];
                }
            }
            if (ev & EV_DIE) continue;
            all |= ev;
            {
                St n; n.x = bx; n.y = by; n.vx = bvx; n.vy = bvy; n.air = bAir; n.parent = head; n.act = a;
                if (seen(key(&n))) continue;
                if (nst >= MAXST) { printf("  (Suchgrenze erreicht)\n"); return all; }
                st[nst] = n;
                if ((ev & EV_DONE) && *doneSt < 0) *doneSt = nst;
                for (k = 0; k < nDirty; k++) ;
                nst++;
            }
        }
        head++;
    }
    return all;
}

int main(void)
{
    int L, fails = 0;
    static byte got[MAX_ROWS][MAX_COLS];
    static int ringSt[MAX_ROWS * MAX_COLS];
    st = malloc(sizeof(St) * MAXST);
    hkey = malloc(sizeof(uint64_t) << HBITS);
    for (L = 0; L < NUM_LEVELS; L++) {
        int r, c, done, nr = 0, ok = 1;
        St s0;
        if (!LoadLevel(levelSrc[L])) { printf("Level %d: LADEFEHLER\n", L + 1); fails++; continue; }
        nEnemy = 0;
        memcpy(origMap, gMap, sizeof gMap);
        origRings = ringsTotal;
        memset(got, 0, sizeof got);
        s0.x = bx; s0.y = by; s0.vx = 0; s0.vy = 0; s0.air = 0;
        bfs(s0, 0, got, ringSt, &done);
        printf("Level %d (%dx%d): %d Zustaende, Ringe ", L + 1, gCols, gRows, nst);
        for (r = 0; r < gRows; r++) for (c = 0; c < gCols; c++) if (origMap[r][c] == T_RING) {
            nr++;
            if (got[r][c]) printf("+"); else { printf("[FEHLT %d,%d]", c, r); ok = 0; }
        }
        /* von jedem Ring aus: Ausgang erreichbar (Tuer offen)? */
        {
            static St ringState[64]; int rc[64], rr_[64], n = 0, i;
            for (r = 0; r < gRows; r++) for (c = 0; c < gCols; c++)
                if (origMap[r][c] == T_RING && got[r][c] && n < 64) { ringState[n] = st[ringSt[r * MAX_COLS + c]]; rc[n] = c; rr_[n] = r; n++; }
            for (i = 0; i < n; i++) {
                static byte g2[MAX_ROWS][MAX_COLS]; static int rs2[MAX_ROWS * MAX_COLS];
                memset(g2, 0, sizeof g2);
                bfs(ringState[i], 1, g2, rs2, &done);
                if (done < 0) { printf(" [vom Ring %d,%d kein Weg zum Ausgang]", rc[i], rr_[i]); ok = 0; }
            }
            if (!n) { memset(got, 0, sizeof got); bfs(s0, 1, got, ringSt, &done); if (done < 0) { printf(" [Ausgang unerreichbar]"); ok = 0; } }
        }
        printf("  %s\n", ok ? "SCHAFFBAR" : "NICHT SCHAFFBAR");
        if (!ok && getenv("KARTE")) {
            static char vis[MAX_ROWS][MAX_COLS]; int i;
            memset(got, 0, sizeof got); bfs(s0, 0, got, ringSt, &done);
            memset(vis, 0, sizeof vis);
            for (i = 0; i < nst; i++) vis[(st[i].y >> 4) / TILE][(st[i].x >> 4) / TILE] = 1;
            for (r = 0; r < gRows; r++) { for (c = 0; c < gCols; c++) {
                const char *m = " #O-^v<>CcLEJ"; char ch = m[origMap[r][c]];
                if (vis[r][c]) ch = (ch == ' ') ? '*' : (ch == 'O' ? '@' : ch);
                putchar(ch); } printf("  %d\n", r); }
        }
        if (!ok) fails++;
    }
    printf(fails ? "%d Level mit Fehlern\n" : "Alle Level schaffbar\n", fails);
    return fails != 0;
}
