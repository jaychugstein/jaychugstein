/* ---------------------------------------------------------------- his faces and moves; b is the time in beats */
#define S2(v) sn((v) * 0.5f)               /* there and back over two beats, crossing the middle on each */
#define C2(v) cs((v) * 0.5f)               /* furthest over ON each beat */
static float frac(float v) { return v - floorf(v); }
static float fmd(float v, float m) { return v - (floorf(v / m) * m); }
static float hit(float b, float q) { return maxf(0, 1 - (frac(b) * q)); }
static float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - (2 * t)); }
static const pb_face_t BASE = { .open = 1, .pup = 1, .w = 17, .c = 3, .zoom = 1, .gl = 0.35f, .eq = {.5f, .5f, .5f, .5f, .5f, .5f} };
static void eqs(pb_face_t *p, float b)
{
    uint32_t r = ((uint32_t)(int32_t)(b * 4) * 2654435761U) ^ 0x9E37U;
    for (int i = 0; i < 6; ++i) { r = (r * 1664525U) + 1013904223U; p->eq[i] = clampf((hit(b, 2.6f) * (1 - (0.1f * (float)i))) + (0.25f * (float)(r >> 24) / 255) + 0.15f, 0.08f, 1); }
    p->lens = LENS_EQ;
}
static float blink(float b, float v) { return fmd(b, 6) < 0.25f ? 0.05f : v; }
enum { /* faces */
    F_BORED = 0, F_SIDEEYE, F_EYEROLL, F_YAWN, F_ASLEEP, F_SAD, F_CRYING, F_WAIT, F_SUSPICIOUS, F_CURIOUS, F_WHOA, F_SMIRK, F_SMILE, F_COOLNOD, F_WHISTLE, F_SING,
    F_CHILL, F_LIPBITE, F_DUCK, F_BUBBLE, F_ROCKOUT, F_BASSFACE, F_LAUGH, F_TONGUE, F_HEARTEYES, F_KISS, F_WINK, F_SCREAM, F_HYPNO, F_DIZZY,
    F_KNOCKED, F_ANGRY, F_INLOVE, F_HOLD, F_SLOWDANCE, ACTS };
#define PEEK p->s = 11
#define NOGL p->pair = PAIR_NONE
#define MTH(W, C, O) p->w = (W), p->c = (C), p->o = (O)
static void act(pb_face_t *p, int a, float b)
{
    const uint8_t pair = p->pair; *p = BASE; p->pair = pair;
    const float h = hit(b, 2.6f), b4 = fmd(b, 4), b8 = fmd(b, 8); const int bi = (int)b;
    switch (a) {
    case F_BORED: PEEK; p->open = blink(b, .5f); p->lx = b8 < 3 ? -1.1f : (b8 < 6 ? 1.1f : .2f); p->ly = .4f; MTH(13, -2.5f, 0); p->sk = 1.2f; break;
    case F_SIDEEYE: PEEK; p->open = .62f; p->lx = 1.5f; p->ly = .1f; p->brow = .4f; p->br = -1.4f; MTH(11, -1, 0); p->mx = 3; break;
    case F_EYEROLL: PEEK; p->open = .95f; p->lx = 1.2f * cs(b * .255f); p->ly = -1.2f * absf(sn(b * .255f)); MTH(12, -2, 0); p->sk = 1.4f; break;
    case F_YAWN: PEEK; { const bool y = b8 < 5; p->open = y ? .05f : .5f; p->brow = y ? -1 : .6f; MTH(10, 0, y ? 11 * sn(b8 / 10) : 0); p->my = -1; p->rot = -3; } break;
    case F_ASLEEP: PEEK; p->eye = EYE_SHUT; p->brow = .8f; p->ba = -.6f; MTH(7 + (1.5f * S2(b / 4)), 0, 4 + (2.5f * S2(b / 4))); p->rot = -6; p->dy = 1 + S2(b / 4); p->mx = -2; break;
    case F_SAD: PEEK; p->open = blink(b, .72f); p->ly = .9f; p->tilt = -.22f; p->brow = 1; p->ba = -2.6f; MTH(12, -5.5f + (.8f * S2(b * 2)), 0); p->rot = -3; break;
    case F_CRYING: NOGL; p->open = .75f; p->ly = .6f; p->tilt = -.25f; p->ba = -3; MTH(13, -6, 5 + (2 * S2(b * 3))); p->tear = 1; p->t = b / 2; break;
    case F_WAIT: PEEK; p->open = blink(b, 1); p->brow = -1.4f; MTH(7, 0, 5); p->lx = b4 < 1.4f ? -1.2f : (b4 < 2.8f ? 1.2f : 0); break;
    case F_SUSPICIOUS: PEEK; p->open = .42f; p->lx = b4 < 2 ? 1.2f : -1.2f; p->ba = 1.5f; p->brow = 1; MTH(11, 0, 0); p->mx = 2; break;
    case F_CURIOUS: PEEK; p->open = blink(b, .95f); p->lx = .9f * S2(b / 2); p->bl = 1.5f; p->br = -1.6f; MTH(10, 2, 0); p->sk = -1.5f; p->rot = 6; break;
    case F_WHOA: NOGL; p->pup = .55f; p->brow = -3; MTH(9, 0, 9); p->dy = -2 * hit(b / 2, 2.6f); break;
    case F_SMIRK: MTH(18, 5.5f, 0); p->sk = -3; p->br = -1.2f; p->rot = 2 * C2(b); p->dy = 2.5f * h; break;
    case F_SMILE: MTH(22, 9, 0); p->brow = -1.2f; p->rot = 3 * C2(b); p->dy = 2 * h; break;
    case F_COOLNOD: MTH(14, 1, 0); p->sk = -1; p->ba = 1; p->dy = 4 * hit(b, 1.8f); break;
    case F_WHISTLE: MTH(5, 0, 3.6f + h); p->rot = 5 * S2(b / 2); p->mx = 3; p->brow = -1.2f; break;
    case F_SING: { static const uint8_t w[4] = {9, 15, 11, 13}, o[4] = {10, 0, 7, 4}; MTH(w[bi & 3], 1, o[bi & 3]); p->ba = -2; p->brow = -1.2f; p->rot = 6 * S2(b / 2); p->dy = 1.5f * h; } break;
    case F_CHILL: PEEK; p->eye = EYE_SHUT; MTH(15, 4, 0); p->rot = 5 * S2(b / 2); p->brow = -.4f; break;
    case F_LIPBITE: p->mouth = MO_BITE; MTH(13, 2.5f, 0); p->ba = 1.4f; p->rot = 3 * C2(b); p->dy = 3 * h; break;
    case F_DUCK: p->mouth = MO_DUCK; p->brow = -1.4f; p->mx = 3 * C2(b); p->rot = 4 * S2(b / 2); break;
    case F_BUBBLE: p->mouth = (b8 >= 6 && b8 < 6.6f) ? MO_POP : MO_BUBBLE; p->bub = b8 < 6 ? minf(13, b8 * 2.2f) : 0; p->brow = b8 > 3 ? -1.2f : 0; p->dy = h; break;
    case F_ROCKOUT: eqs(p, b); MTH(21, 8, 8 + (2 * h)); p->teeth = 5; p->rot = 8 * C2(b); p->dy = 3 * h; break;
    case F_BASSFACE: MTH(15, -4, 7); p->sk = -2.6f; p->teeth = 3.4f; p->brow = 1.6f; p->ba = 3.2f; p->dy = 3 * h; p->mx = -2; break;
    case F_LAUGH: NOGL; p->eye = EYE_HAPPY; MTH(18, 6, 12 + (2 * S2(b * 4))); p->teeth = 4; p->dy = 1.5f * S2(b * 4); p->rot = 4 * S2(b / 2); break;
    case F_TONGUE: PEEK; p->wink = 1; MTH(17, 5, 0); p->tongue = .75f + (.25f * h); p->rot = 7; p->brow = -1.2f; break;
    case F_HEARTEYES: NOGL; p->eye = EYE_HEART; p->pup = 2.2f * h; MTH(18, 8, 0); p->brow = -2; p->blush = 1; p->rot = 3 * C2(b); break;
    case F_KISS: if (b4 < 1.6f) { MTH(3, 0, 3.4f); p->rot = -5; } else { MTH(16, 5, 0); p->rot = 2; } break;
    case F_WINK: PEEK; p->wink = (b4 > 1 && b4 < 3) ? 1 : 0; p->open = .85f; MTH(16, 5, 0); p->sk = -3; p->rot = p->wink ? 4 : 0; break;
    case F_SCREAM: p->lens = LENS_RINGS; p->t = b; MTH(15, 2, 16); p->teeth = 4; p->brow = -1.2f; p->dx = 1.4f * S2(b * 8); p->dy = -2; break;
    case F_HYPNO: p->lens = LENS_SPIRAL; p->t = b / 4; MTH(8, 0, 5); p->rot = 4 * S2(b / 4); break;
    case F_DIZZY: NOGL; p->eye = EYE_SPIRAL; p->t = b / 3; p->mouth = MO_WAVY; p->w = 16; p->rot = 8 * S2(b / 3); p->brow = -1.5f; p->ba = -2; break;
    case F_KNOCKED: NOGL; p->eye = EYE_X; MTH(12, -1, 0); p->tongue = .9f; p->rot = -8; p->dy = 1; break;
    case F_ANGRY: PEEK; p->open = .7f; p->tilt = .3f; p->ba = 3.4f; p->brow = 1.2f; MTH(14, -4, 6); p->teeth = 4; p->dx = .8f * S2(b * 6); break;
    case F_INLOVE: p->lens = LENS_HEART; p->pup = 2 * h; MTH(17, 6, 0); p->blush = 1; p->rot = 5 * C2(b); p->dy = 1.5f * h; break;
    case F_HOLD: PEEK; p->s = 7; p->pup = .7f; p->brow = -1.6f; MTH(6, 0, 4); p->dy = -2; p->dx = .7f * S2(b * 9); p->zoom = 1 - minf(.12f, b * .012f); break;
    case F_SLOWDANCE: PEEK; p->eye = EYE_SHUT; MTH(14, 5, 0); p->blush = 1; p->brow = -.6f; break;
    default: break;
    }
}
static void blend(pb_face_t *o, const pb_face_t *a, const pb_face_t *b, float t)
{
    const float *A = (const float *)a, *B = (const float *)b; float *O = (float *)o;
    const int n = (int)(offsetof(pb_face_t, eye) / sizeof(float)); const pb_face_t pick_ = t > 0.5f ? *b : *a;
    for (int i = 0; i < n; ++i) O[i] = A[i] + ((B[i] - A[i]) * t);
    (void)memcpy((uint8_t *)o + offsetof(pb_face_t, eye), (const uint8_t *)&pick_ + offsetof(pb_face_t, eye), sizeof(pb_face_t) - offsetof(pb_face_t, eye));
}
/* ---------------------------------------------------------------- dancing. This goes on top of any face, so he never
   stops moving. b counts beats from the start of the move, k is how big he's dancing, and kick is the last thump fading */
enum { D_NOD = 0, D_TWOSTEP, D_CORNERS, D_NECK, D_ROLL, D_BOUNCE, D_HEADBANG, D_LEAN, D_ROBOT, D_POP, D_WAVE, D_KICKS, D_SHIMMY, D_BOP, DANCES };
/* a nod: drops fast, hits bottom (1) exactly on the beat, and floats back up past level */
static float dip(float b) { const float u = frac(b); if (u < .5f) return 1 - (1.35f * ease(u * 2)); const float v = (u * 2) - 1; return -.35f + (1.35f * v * v); }
/* a row of poses, one a beat. He holds each, then moves in the last part q of the beat to land on the next */
static float pose(const int8_t *v, int n, float b, float q)
{
    const float u = frac(b), t = u < 1 - q ? 0 : ease((u - 1 + q) / q); const int i = (int)fmd(floorf(b), (float)n);
    return (float)v[i] + ((float)(v[(i + 1) % n] - v[i]) * t);
}
static void dance(pb_face_t *p, int d, float b, float k, float kick)
{
    static const int8_t LR[2] = {-1, 1}, CORN[4] = {-1, -1, 1, 1}, NECK[4] = {-1, 0, 1, 0}, LEAN[8] = {0, 3, 6, 9, -2, 0, 0, 0}, LPIT[8] = {0, 0, 0, 0, -10, 0, 0, 0},
        RY[8] = {-14, -14, 14, 14, 0, 0, -14, 14}, RP[8] = {0, 9, 9, 0, 0, 12, -8, -8}, RR[8] = {-7, -7, 7, 7, 0, 0, 9, -9}, PY[4] = {-15, 12, 0, 16}, PP[4] = {6, -8, 13, 0}, PR[4] = {-8, 5, 0, 9},
        BY[8] = {-16, 16, 0, 0, 16, -16, 0, 0}, BR[8] = {-9, 9, 0, 0, 9, -9, 0, 0}, BP[8] = {0, 0, 0, 0, 0, 0, -12, 15};
    const float n = dip(b), u = frac(b), up = sn(u * .5f), b4 = fmd(b, 4), b8 = fmd(b, 8); float yaw = 0, pit = 0, rot = 0, dx = 0, dy = 0, z = 0, sq = .07f * maxf(0, n);
    switch (d) {
    case D_NOD: pit = (b4 >= 3 ? 10 * dip(b * 2) : 13 * n); yaw = b8 >= 4 ? 7 * pose(LR, 2, b * .5f, .2f) : 0; dy = 2 * n; break;
    case D_TWOSTEP: { const float q = pose(LR, 2, b, .55f); dx = 14 * q; rot = 7 * q; yaw = 9 * q; dy = -6 * up; pit = 7 * n; sq = .13f * maxf(0, n); } break;
    case D_CORNERS: yaw = 15 * pose(CORN, 4, b, .4f); dx = yaw * .45f; rot = yaw * .25f; pit = 12 * n; break;
    case D_NECK: { const float q = pose(NECK, 4, b, .3f); dx = 21 * q; yaw = -6 * q; pit = 3 * n; p->brow -= 1.5f; } break;
    case D_ROLL: yaw = 16 * cs(b / 4); rot = 7 * cs(b / 4); dx = 7 * cs(b / 4); pit = (9 * sn(b / 4)) + (6 * n); break;
    case D_BOUNCE: dy = (-12 * up) + 3; sq = (.24f * maxf(0, n)) - (.1f * up); rot = 5 * pose(LR, 2, b, .6f); pit = 4 * n; break;
    case D_HEADBANG: pit = 19 * n; dy = 5 * n; z = .13f * maxf(0, n); yaw = b4 >= 2 ? 10 * pose(LR, 2, b, .5f) : 0; break;
    case D_LEAN: z = .04f * pose(LEAN, 8, b, .35f); pit = (8 * n) + pose(LPIT, 8, b, .25f); dy = z * 12; rot = b8 >= 4 ? 4 * pose(LR, 2, b, .5f) : 0; break;
    case D_ROBOT: yaw = pose(RY, 8, b, .13f); pit = pose(RP, 8, b, .13f); rot = pose(RR, 8, b, .13f); dx = yaw * .5f; sq = 0; break;
    case D_POP: { const float j = u < .3f ? (1 - (u / .3f)) * 3 * S2(b * 10) : 0; yaw = pose(PY, 4, b, .16f) + j; pit = pose(PP, 4, b, .16f) + j; rot = pose(PR, 4, b, .16f); dx = yaw * .6f; } break;
    case D_WAVE: dx = 14 * S2(b / 2); rot = 10 * S2((b - .4f) / 2); yaw = 12 * S2((b - .8f) / 2); pit = 8 * n; break;
    case D_KICKS: pit = (18 * kick) - 4; sq = .13f * kick; dy = 3 * kick; z = .06f * kick; yaw = 9 * pose(CORN, 4, b * .5f, .2f); rot = yaw * .4f; break;
    case D_SHIMMY: dx = (5 * S2(b * 4)) + (8 * pose(CORN, 4, b, .4f)); rot = 5 * pose(CORN, 4, b, .4f); yaw = 4 * S2(b * 4); pit = 5 * n; break;
    default: yaw = pose(BY, 8, b, .35f); dx = yaw; rot = pose(BR, 8, b, .35f); pit = pose(BP, 8, b, .3f) + ((b8 >= 2 && b8 < 4) ? 13 * dip(b * 2) : (b8 < 6 ? 5 * n : 0)); dy = b8 < 2 || (b8 >= 4 && b8 < 6) ? -5 * up : 0; z = b8 >= 7 ? .12f * (1 - u) : 0; break;
    }
    p->yaw = yaw * k; p->pit = pit * k; p->rot = rot * k; p->dx = dx * k; p->dy = dy * k; p->zoom = 1 + (z * k); p->sq = sq * k;
    /* big, but never off the edge of the screen */
    const float X = p->dx + p->yaw + (p->rot * .7f), Y = p->dy + p->pit;
    p->dx += clampf(X, -19, 19) - X; p->dy += clampf(Y, -7, 14) - Y;
    /* the loose bits follow a moment later: his brows jump, his glasses hop and his mouth bounces */
    p->brow -= 1.6f * k * dip(b - .13f); p->gy -= 1.8f * k * dip(b - .16f); p->my += k * dip(b - .08f);
}
/* changing glasses. x goes from 0 to 1, and the new pair is on exactly at 1 */
enum { SW_TOSS = 0, SW_SLIDE, SW_DROP, SW_SNAP, SW_POP, SW_COUNT };
static void swap_glasses(pb_face_t *p, int how, uint8_t a, uint8_t b, float x)
{
    const bool one = x < 0.5f; const float u = one ? ease(x * 2) : ease((x * 2) - 1);
    p->pair = one ? a : b; if (how != SW_POP) p->s = 0;
    switch (how) {
    case SW_TOSS: p->gy = one ? -62 * u : -62 * (1 - u); p->grot = one ? -70 * x : 0; break;
    case SW_SLIDE: p->gx = one ? -128 * u : 128 * (1 - u); break;
    case SW_DROP: p->gy = one ? 62 * u * u : -62 * (1 - u); p->grot = one ? 50 * x : 0; break;
    case SW_SNAP: if (x < .55f) { p->pair = a; p->split = ease(x * 2) * 1.05f; } else { p->pair = b; p->gy = -62 * (1 - ease((x - .55f) / .45f)); } break;
    default: { const float f = absf((x * 2) - 1); p->zoom = 1 + (.5f * (1 - f) * (1 - f)); } break;
    }
}
