/* ---------------------------------------------------------------- drawing */
static float absf(float v) { return v < 0 ? -v : v; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float maxf(float a, float b) { return a > b ? a : b; }
static float minf(float a, float b) { return a < b ? a : b; }
static float s_sin[65];
static void sin_init(void) { if (s_sin[16] == 0.0f) for (int i = 0; i <= 64; ++i) s_sin[i] = sinf((float)i * 6.2831853f / 64.0f); }
static float sn(float turns)          /* sine, with a full circle being 1 */
{
    turns -= floorf(turns);
    const float x = turns * 64.0f; const int i = (int)x; const float f = x - (float)i;
    return s_sin[i & 63] + ((s_sin[(i & 63) + 1] - s_sin[i & 63]) * f);
}
static float cs(float turns) { return sn(turns + 0.25f); }

typedef struct { float x, y; } pt_t;
typedef struct { float ca, sa, z, dx, dy, yaw, pit, sq, wide; bool g; float cg, sg, gx, gy, s, sp_c, sp_s, spx, spy; } xf_t;
typedef struct { uint8_t *fb, *mask; const xf_t *x; } ctx_t;   /* mask: what the glasses cover */

static pt_t xform(const xf_t *f, float x, float y)
{
    if (f->g) {                                   /* glasses move on their own first */
        float X = x - 64.0f, Y = y - 21.0f;
        const float a = (X * f->cg) - (Y * f->sg), b = (X * f->sg) + (Y * f->cg);
        X = (a * f->sp_c) - (b * f->sp_s); Y = (a * f->sp_s) + (b * f->sp_c);
        x = 64.0f + X + f->gx + f->spx; y = 21.0f + Y + f->s + f->gy + f->spy;
    }
    /* his head is round: turning or nodding moves the middle of his face the furthest, and the edges hardly at all */
    float X = x - 64.0f, Y = y - 32.0f;
    const float kx = 1.0f - (X * X * (1.0f / 4900.0f)), ky = 1.0f - (Y * Y * (1.0f / 2025.0f));
    X = (X * f->wide) + (kx > 0 ? f->yaw * kx : 0); Y = Y - ((Y - 26.0f) * f->sq) + (ky > 0 ? f->pit * ky : 0) - 34.0f;
    const pt_t p = { 64.0f + f->dx + (((X * f->ca) - (Y * f->sa)) * f->z), 32.0f + f->dy + ((34.0f + (X * f->sa) + (Y * f->ca)) * f->z) };
    return p;
}
static void span(uint8_t *fb, int y, int a, int b, bool on)
{
    if (y < 0 || y >= PB_H) return;
    if (a < 0) a = 0;
    if (b >= PB_W) b = PB_W - 1;
    uint8_t *q = &fb[(y >> 3) * PB_W]; const uint8_t m = (uint8_t)(1U << (y & 7));
    for (int x = a; x <= b; ++x) q[x] = on ? (uint8_t)(q[x] | m) : (uint8_t)(q[x] & ~m);
}
static void fill_(uint8_t *fb, const pt_t *p, int n, bool on)
{
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < n; ++i) { lo = minf(lo, p[i].y); hi = maxf(hi, p[i].y); }
    int y0 = (int)floorf(lo), y1 = (int)ceilf(hi);
    if (y0 < 0) y0 = 0;
    if (y1 > PB_H - 1) y1 = PB_H - 1;
    for (int y = y0; y <= y1; ++y) {
        const float yc = (float)y + 0.5f; float xs[16]; int c = 0;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            if ((p[i].y <= yc) != (p[j].y <= yc)) {
                if (c < 16) xs[c++] = p[i].x + ((yc - p[i].y) * (p[j].x - p[i].x) / (p[j].y - p[i].y));
            }
        }
        for (int i = 1; i < c; ++i) { const float v = xs[i]; int j = i; while (j && xs[j - 1] > v) { xs[j] = xs[j - 1]; --j; } xs[j] = v; }
        for (int i = 0; i + 1 < c; i += 2) {
            const int a = (int)ceilf(xs[i] - 0.5f), b = (int)ceilf(xs[i + 1] - 0.5f) - 1;
            if (b >= a && b >= 0 && a < PB_W) span(fb, y, a, b, on);
        }
    }
}
static void poly(const ctx_t *c, const pt_t *p, int n, bool on)
{
    pt_t q[52];
    if (n > 52) n = 52;
    for (int i = 0; i < n; ++i) q[i] = xform(c->x, p[i].x, p[i].y);
    fill_(c->fb, q, n, on);
    if (c->mask) fill_(c->mask, q, n, true);
}
static void dot(const ctx_t *c, pt_t m, float r, bool on)
{
    for (int y = (int)floorf(m.y - r); y <= (int)ceilf(m.y + r); ++y) {
        if (y < 0 || y >= PB_H) continue;
        const float d = (float)y + 0.5f - m.y, h2 = (r * r) - (d * d);
        if (h2 <= 0) continue;
        const float h = sqrtf(h2); const int a = (int)ceilf(m.x - h - 0.5f), b = (int)ceilf(m.x + h - 0.5f) - 1;
        if (b >= a) { span(c->fb, y, a, b, on); if (c->mask) span(c->mask, y, a, b, true); }
    }
}
static void path(const ctx_t *c, const pt_t *p, int n, float w, bool on)
{
    const float r = w * 0.5f * c->x->z; pt_t a = xform(c->x, p[0].x, p[0].y);
    dot(c, a, r, on);
    for (int i = 1; i < n; ++i) {
        const pt_t b = xform(c->x, p[i].x, p[i].y); const float X = b.x - a.x, Y = b.y - a.y, l = sqrtf((X * X) + (Y * Y));
        if (l > 0.05f) {
            const float nx = -Y / l * r, ny = X / l * r;
            const pt_t q[4] = { {a.x + nx, a.y + ny}, {b.x + nx, b.y + ny}, {b.x - nx, b.y - ny}, {a.x - nx, a.y - ny} };
            fill_(c->fb, q, 4, on);
            if (c->mask) fill_(c->mask, q, 4, true);
        }
        dot(c, b, r, on); a = b;
    }
}
static void line(const ctx_t *c, float x0, float y0, float x1, float y1, float w, bool on) { const pt_t p[2] = { {x0, y0}, {x1, y1} }; path(c, p, 2, w, on); }

/* round, or squarer as 'sq' goes up */
static int ring(pt_t *p, int n, float cx, float cy, float rx, float ry, float sq)
{
    for (int i = 0; i < n; ++i) {
        float a = cs((float)i / (float)n), b = sn((float)i / (float)n);
        if (sq > 0) { const float m = 1.0f / maxf(absf(a), absf(b)); const float k = 1.0f + (sq * (m - 1.0f)); a *= k; b *= k; }
        p[i].x = cx + (rx * a); p[i].y = cy + (ry * b);
    }
    return n;
}
static int heart(pt_t *p, float cx, float cy, float r)
{
    for (int i = 0; i < 32; ++i) {
        const float a = (float)i / 32.0f, s = sn(a);
        p[i].x = cx + (r * s * s * s);
        p[i].y = cy - (r * ((13.0f * cs(a)) - (5.0f * cs(2 * a)) - (2.0f * cs(3 * a)) - cs(4 * a)) / 16.0f);
    }
    return 32;
}
static int shape(const float (*v)[2], int n, pt_t *p, float cx, float cy, float k, float sx, float sy)
{
    for (int i = 0; i < n; ++i) { p[i].x = cx + (v[i][0] * k * sx); p[i].y = cy + (v[i][1] * sy); }
    return n;
}
static int lens_shape(int pair, float k, float cx, float cy, float sx, float sy, pt_t *p)
{
    static const float classic[7][2] = { {-22, -11}, {22, -12}, {23, -8}, {19, 3}, {12, 10.5f}, {-10, 10.5f}, {-18, 4} };
    switch (pair) {
        case PAIR_CLASSIC: return shape(classic, 7, p, cx, cy, k, sx, sy);
        case PAIR_HEART: return heart(p, cx, cy, 17 * sx);
        default: return ring(p, 28, cx, cy, 20 * sx, 12 * sy, 0.55f);
    }
}

enum { EYE_BALL = 0, EYE_SHUT, EYE_HAPPY, EYE_HEART, EYE_X, EYE_SPIRAL, EYE_TIGHT };
enum { MO_LINE = 0, MO_WAVY, MO_BITE, MO_BUBBLE, MO_POP, MO_DUCK };
enum { LENS_GLEAM = 0, LENS_EQ, LENS_RINGS, LENS_SPIRAL, LENS_HEART };

static void draw_eyes(const ctx_t *c, const pb_face_t *p, float peek, float away)
{
    const float ey0 = 15.0f + ((1 - peek) * away * 7) + p->eyey, sc = 1.0f + (0.12f * away * (1 - peek));
    pt_t q[52];
    for (int k = -1; k <= 1; k += 2) {
        const float K = (float)k, cx = 64 + (K * 25), cy = ey0, ex = cx + (p->lx * 2);
        int e = p->eye;
        if (p->wink == k) e = EYE_HAPPY;
        if (e == EYE_SHUT || (e == EYE_BALL && p->open < 0.12f)) {
            const pt_t l[4] = { {ex - 9, cy + 1}, {ex - 4, cy + 3.6f}, {ex + 4, cy + 3.6f}, {ex + 9, cy + 1} }; path(c, l, 4, 2.4f, true);
        } else if (e == EYE_HAPPY) {
            const pt_t l[5] = { {ex - 9, cy + 3}, {ex - 5, cy - 1.5f}, {ex, cy - 3}, {ex + 5, cy - 1.5f}, {ex + 9, cy + 3} }; path(c, l, 5, 3, true);
        } else if (e == EYE_HEART) poly(c, q, heart(q, ex, cy, 9.5f + p->pup), true);
        else if (e == EYE_X) { line(c, ex - 6, cy - 5, ex + 6, cy + 5, 3, true); line(c, ex - 6, cy + 5, ex + 6, cy - 5, 3, true); }
        else if (e == EYE_TIGHT) { const pt_t l[3] = { {ex - (K * 8), cy - 4}, {ex + (K * 5), cy}, {ex - (K * 8), cy + 4} }; path(c, l, 3, 3, true); }
        else if (e == EYE_SPIRAL) {
            for (int i = 0; i < 40; ++i) { const float a = ((float)i * 0.083f) + (K * p->t * 0.8f), r = 0.8f + ((float)i * 0.22f); q[i].x = ex + (r * cs(a)); q[i].y = cy + (r * 0.9f * sn(a)); }
            path(c, q, 40, 1.5f, true);
        } else {
            const float rx = 11 * sc, ry = 8 * sc, top = cy - ry + (2 * ry * (1 - p->open)), sl = K * p->tilt;
            const int n = ring(q, 26, ex, cy, rx, ry, 0);
            for (int i = 0; i < n; ++i) q[i].y = maxf(q[i].y, top - (sl * (q[i].x - ex)));
            poly(c, q, n, true);
            const float px = ex + (p->lx * 5), py = maxf(cy + (p->ly * 2.6f), top + 2.6f), r = 4.3f * p->pup;
            poly(c, q, ring(q, 14, px, py, r, r, 0), false); poly(c, q, ring(q, 8, px - 1.5f, py - 1.6f, 1.4f, 1.4f, 0), true);
            const pt_t l[4] = { {ex - 14, top - 10 + (sl * 14)}, {ex + 14, top - 10 - (sl * 14)}, {ex + 14, top - (sl * 14)}, {ex - 14, top + (sl * 14)} }; poly(c, l, 4, false);
            if (p->open < 0.95f) line(c, ex - 11, top + (sl * 11), ex + 11, top - (sl * 11), 2, true);
        }
        if (p->tear > 0.5f && k > 0) {
            const float f = (p->t * 0.9f) - floorf(p->t * 0.9f), ty = cy + 9 + (f * 30);
            const pt_t l[4] = { {ex + 6, ty - 5}, {ex + 8.6f, ty}, {ex + 6, ty + 2.6f}, {ex + 3.4f, ty} }; poly(c, l, 4, true);
        }
    }
}

#define MN 24
static float puff(float u, float e) { const float a = 1.0f - powf(absf(u), 2.4f); return a <= 0 ? 0 : powf(a, e); }
static void draw_mouth(const ctx_t *c, const pb_face_t *p, float s)
{
    static float pf[MN + 1];
    if (pf[MN / 2] == 0) for (int i = 0; i <= MN; ++i) pf[i] = puff(((float)i / MN * 2) - 1, 0.6f);
    const float w = p->w, cx = 64 + p->mx, cy = 47.5f - (p->c * 0.15f) + (s * 0.62f) + p->my, t = 3.4f, o = p->o;
    pt_t U[MN + 1], L[MN + 1], A[(2 * MN) + 4]; pt_t q[52];
    for (int i = 0; i <= MN; ++i) {
        const float u = ((float)i / MN * 2) - 1, m = cy - (p->c * ((u * u) - 0.35f)) + (p->sk * u);
        U[i].x = L[i].x = cx + (u * w); U[i].y = m - (o * 0.4f * pf[i]); L[i].y = m + (o * 0.6f * pf[i]);
    }
    const float m0 = cy + (p->c * 0.35f);
    if (p->mouth == MO_WAVY) { for (int i = 0; i <= MN; ++i) U[i].y = cy + (2.4f * sn((((float)i / MN * 2) - 1) * 1.43f + p->t)); path(c, U, MN + 1, t, true); return; }
    if (p->mouth == MO_BITE) {
        for (int i = 0; i <= MN; ++i) U[i].y = cy - (p->c * ((((float)i / MN * 2) - 1) * (((float)i / MN * 2) - 1) - 0.35f));
        path(c, U, MN + 1, t, true);
        const float y = m0 + 1, x = cx + 3; const pt_t a[4] = { {x - 7, y}, {x + 7, y - 0.6f}, {x + 6, y + 3}, {x - 6, y + 3.4f} }; poly(c, a, 4, true);
        const pt_t l[4] = { {x - 9, y + 4.2f}, {x - 5, y + 6.6f}, {x + 4, y + 6.4f}, {x + 8.5f, y + 3.6f} }; path(c, l, 4, 2.2f, true); return;
    }
    if (p->mouth == MO_BUBBLE) {
        line(c, cx - 6, cy, cx + 6, cy, t, true);
        if (p->bub > 1) {
            const float r = p->bub; poly(c, q, ring(q, 28, cx, cy + 1, r + 1.3f, r + 1.3f, 0), false); poly(c, q, ring(q, 28, cx, cy + 1, r, r, 0), true);
            if (r > 2.2f) poly(c, q, ring(q, 28, cx, cy + 1, r - 1.5f, r - 1.5f, 0), false);
            if (r > 5) line(c, cx - (r * 0.5f), cy - (r * 0.35f), cx - (r * 0.25f), cy - (r * 0.6f), 1.6f, true);
        }
        return;
    }
    if (p->mouth == MO_POP) {
        for (int i = 0; i < 10; ++i) { const float a = (float)i * 0.1f; line(c, cx + (cs(a) * 8), cy + (sn(a) * 6), cx + (cs(a) * 13), cy + (sn(a) * 9.5f), 1.8f, true); }
        poly(c, q, ring(q, 14, cx, cy, 4, 3, 0), true); return;
    }
    if (p->mouth == MO_DUCK) {
        poly(c, q, ring(q, 24, cx, cy - 2, 8, 3.2f, 0.2f), true); poly(c, q, ring(q, 24, cx, cy + 3, 9, 3.6f, 0.2f), true);
        line(c, cx - 6, cy + 0.4f, cx + 6, cy + 0.4f, 1.3f, false); return;
    }
    if (o <= 1.2f) path(c, U, MN + 1, t, true);
    else {
        const bool clench = p->teeth > 0.5f && o < 11;
        for (int i = 0; i <= MN; ++i) { A[i] = U[i]; A[(2 * MN) + 1 - i] = L[i]; }
        poly(c, A, (2 * MN) + 2, clench);
        if (!clench && p->teeth > 0.5f) {
            int n = 0;
            for (int i = 1; i < MN; ++i) A[n++] = U[i];
            for (int i = MN - 1; i > 0; --i) { A[n].x = U[i].x; A[n++].y = minf(U[i].y + (t * 0.5f) + p->teeth, L[i].y); }
            poly(c, A, n, true);
        }
        path(c, U, MN + 1, t, true); path(c, L, MN + 1, t, true);
        if (clench) { for (int i = 0; i <= MN; ++i) A[i].x = U[i].x, A[i].y = (U[i].y + L[i].y) * 0.5f; path(c, &A[3], MN - 5, 1.5f, false); }
    }
    if (p->tongue > 0.05f) {
        const float y = (o > 1.2f) ? L[MN / 2].y : m0, x = cx + 3, h = 9 * p->tongue;
        const pt_t b[6] = { {x - 7.5f, y + 1}, {x + 7.5f, y + 1}, {x + 7.5f, y + h - 3}, {x + 4, y + h + 1.6f}, {x - 4, y + h + 1.6f}, {x - 7.5f, y + h - 3} };
        const pt_t a[6] = { {x - 6, y - 0.5f}, {x + 6, y - 0.5f}, {x + 6, y + h - 4}, {x + 3.5f, y + h}, {x - 3.5f, y + h}, {x - 6, y + h - 4} };
        poly(c, b, 6, false); poly(c, a, 6, true); line(c, x, y + 2, x, y + (h * 0.6f), 1.2f, false);
    }
}

static void draw_lens(const ctx_t *c, const pb_face_t *p, float K, float cx, float cy)
{
    const int pr = p->pair; pt_t q[52];
    if (pr == PAIR_SHUTTER) { for (int i = -2; i <= 2; ++i) line(c, cx - 16, cy + ((float)i * 4.6f) + 2, cx + 16, cy + ((float)i * 4.6f) + 2, 1.7f, false); return; }
    if (p->lens == LENS_GLEAM) {
        const float f = pr == PAIR_HEART ? 0.65f : 1;
        const float sw = f == 1 ? 19 : 12, h = 8 * f, c0 = cy, lo = cx - sw + 1, hi = cx + sw - 1, g = minf(1, f + 0.2f);
        for (int i = 0; i < 2; ++i) {
            const float x = cx - sw + (p->gl * 2 * sw) + (i ? 7.5f * g : 0) - 2, ww = i ? 2 : 5 * g;
            const pt_t l[4] = { {clampf(x - (h * 0.5f), lo, hi), c0 + h}, {clampf(x - (h * 0.5f) + ww, lo, hi), c0 + h}, {clampf(x + (h * 0.5f) + ww, lo, hi), c0 - h}, {clampf(x + (h * 0.5f), lo, hi), c0 - h} };
            poly(c, l, 4, false);
        }
        return;
    }
    const float fr = 3;
    poly(c, q, lens_shape(pr, K, cx, cy + (pr == PAIR_CLASSIC ? 0.6f : 0), 1 - (fr / 18), 1 - (fr / 11.5f), q), false);
    if (p->lens == LENS_EQ) {
        const int n = pr == PAIR_HEART ? 4 : 6; const float x0 = cx - (4.6f * (float)(n - 1) * 0.5f) - 1.5f, lim = 6.5f;
        for (int i = 0; i < n; ++i) {
            const float hh = (p->eq[i] * 12.5f) + 1, x = x0 + ((float)i * 4.6f), l = lim - ((i == 0 || i == n - 1) ? 2.5f : 0), y = maxf(-6.5f, l - hh);
            const pt_t b[4] = { {x, cy + l}, {x + 3, cy + l}, {x + 3, cy + y}, {x, cy + y} }; poly(c, b, 4, true);
        }
    } else if (p->lens == LENS_RINGS) {
        for (int i = 0; i < 3; ++i) {
            float r = p->t + ((float)i / 3); r = (r - floorf(r)) * 11;
            if (r > 1.5f) { const int n = ring(q, 22, cx, cy - 0.5f, minf(r * 1.4f, 16), minf(r, 8.6f), 0); q[n] = q[0]; path(c, q, n + 1, 1.5f, true); }
        }
    } else if (p->lens == LENS_SPIRAL) {
        for (int i = 0; i < 44; ++i) { const float a = ((float)i * 0.08f) - p->t, r = 0.6f + ((float)i * 0.26f); q[i].x = cx + (r * cs(a)); q[i].y = cy - 0.5f + (r * 0.72f * sn(a)); }
        path(c, q, 44, 1.5f, true);
    } else if (p->lens == LENS_HEART) poly(c, q, heart(q, cx, cy - 0.5f, 7 + p->pup), true);
}

static void draw_glasses(uint8_t *fb, const pb_face_t *p, const xf_t *base)
{
    static uint8_t sheet[PB_W * PB_H / 8], mask[PB_W * PB_H / 8];
    (void)memset(sheet, 0, sizeof(sheet)); (void)memset(mask, 0, sizeof(mask));
    const int pr = p->pair; pt_t q[52];
    for (int k = -1; k <= 1; k += 2) {
        const float K = (float)k; xf_t x = *base;
        x.g = true; x.yaw *= 1.22f; x.pit *= 1.12f;          /* they sit out in front, so they swing further */
        x.cg = cs(p->grot / 360); x.sg = sn(p->grot / 360); x.gx = p->gx; x.gy = p->gy; x.s = p->s;
        x.sp_c = cs(p->split * K * 0.153f); x.sp_s = sn(p->split * K * 0.153f); x.spx = K * p->split * 16; x.spy = p->split * p->split * 46;
        const ctx_t c = { sheet, mask, &x }, d = { sheet, NULL, &x };
        if (pr == PAIR_VISOR) {
            if (k < 0) continue;
            const pt_t v[7] = { {12, 9}, {116, 9}, {114, 27}, {84, 33}, {64, 28}, {44, 33}, {14, 27} }, in[7] = { {17, 13}, {111, 13}, {109.5f, 24.5f}, {84, 29.5f}, {64, 25}, {44, 29.5f}, {18.5f, 24.5f} };
            poly(&c, v, 7, true); poly(&d, in, 7, false);
            const float a = 64 + (40 * sn(p->t * 0.5f)), dir = cs(p->t * 0.5f) < 0 ? -9 : 9;
            for (int i = 0; i < 3; ++i) poly(&d, q, ring(q, 16, clampf(a - (dir * (float)i), 24, 104), 18.5f, 7 - (2 * (float)i), 4 - (float)i, 0.3f), true);
            continue;
        }
        const bool sm = pr == PAIR_HEART; const float cx = 64 + (K * (sm ? 25 : 27)), cy = 21.5f;
        poly(&c, q, lens_shape(pr, K, cx, cy, 1, 1, q), true);
        const float hy = pr == PAIR_CLASSIC ? -9 : -4;
        line(&c, 64 + (K * (sm ? 40 : 47)), cy + hy, 64 + (K * 60), cy + hy + 2, 2.6f, true);
        if (p->split < 0.05f && k < 0) {
            const pt_t b[3] = { {56, cy + hy + 1}, {64, cy + hy - 1}, {72, cy + hy + 1} }; path(&c, b, 3, 2.6f, true);
        }
        draw_lens(&d, p, K, cx, cy);
    }
    /* put them over what's there, with a thin dark edge so they stand out */
    for (int pg = 0; pg < PB_H / 8; ++pg) for (int x = 0; x < PB_W; ++x) {
        const int i = (pg * PB_W) + x; uint8_t m = 0;
        for (int e = -1; e <= 1; ++e) {
            if (x + e < 0 || x + e >= PB_W) continue;
            const uint8_t v = mask[i + e]; m |= (uint8_t)(v | (v << 1) | (v >> 1));
            if (pg > 0) m |= (uint8_t)(mask[i + e - PB_W] >> 7);
            if (pg < (PB_H / 8) - 1) m |= (uint8_t)(mask[i + e + PB_W] << 7);
        }
        fb[i] = (uint8_t)((fb[i] & ~m) | sheet[i]);
    }
}

void pb_draw_face(uint8_t *fb, const pb_face_t *p)
{
    sin_init();
    xf_t x = { .ca = cs(p->rot / 360), .sa = sn(p->rot / 360), .z = p->zoom, .dx = p->dx, .dy = p->dy, .yaw = p->yaw, .pit = p->pit, .sq = p->sq, .wide = 1 + (p->sq * .45f) };
    const ctx_t c = { fb, NULL, &x };
    const float peek = clampf(p->s / 11, 0, 1), away = p->pair == PAIR_NONE ? 1 : minf(1, (absf(p->gx) / 70) + (absf(p->gy) / 30) + p->split);
    if (maxf(peek, away) > 0.15f) draw_eyes(&c, p, peek, away);
    for (int k = -1; k <= 1; k += 2) {
        const float K = (float)k, cx = 64 + (K * 26), by = maxf(3, 4.6f + ((1 - peek) * away * 4) + p->brow + (k < 0 ? p->bl : p->br));
        const pt_t l[3] = { {cx - (K * 14), by + p->ba}, {cx - (K * 2), by - 1.6f - (p->ba * 0.3f)}, {cx + (K * 14), by + 1 - (p->ba * 0.6f)} }; path(&c, l, 3, 3, true);
    }
    draw_mouth(&c, p, p->s);
    if (p->blush > 0.5f) for (int k = -1; k <= 1; k += 2) for (int i = 0; i < 3; ++i) {
        const float a = 64 + ((float)k * 36) + ((float)i * 4) - 5, b = 44 + (p->s * 0.4f); line(&c, a, b, a - 2, b + 4, 1.5f, true);
    }
    if (p->pair != PAIR_NONE && absf(p->gy) < 70 && absf(p->gx) < 130 && p->split < 1.02f) draw_glasses(fb, p, &x);
}
