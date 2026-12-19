/* ---------------------------------------------------------------- small letters. M, N and W are wider so they read clearly */
static const uint16_t FNT[] = { /* A-Z without M N W (those are below), then 0-9 */
    ['A'] = 025755, ['B'] = 065656, ['C'] = 034443, ['D'] = 065556, ['E'] = 074647, ['F'] = 074644, ['G'] = 034553, ['H'] = 055755, ['I'] = 072227, ['J'] = 011152,
    ['K'] = 055655, ['L'] = 044447, ['O'] = 025552, ['P'] = 065644, ['Q'] = 025563, ['R'] = 065655, ['S'] = 034216, ['T'] = 072222, ['U'] = 055557, ['V'] = 055552,
    ['X'] = 055255, ['Y'] = 055222, ['Z'] = 071247, ['0'] = 075557, ['1'] = 026227, ['2'] = 061247, ['3'] = 061216, ['4'] = 055711, ['5'] = 074616, ['6'] = 034752,
    ['7'] = 071222, ['8'] = 025252, ['9'] = 025316, ['.'] = 000002, ['-'] = 000700, ['!'] = 022202, ['?'] = 061202, [':'] = 002020, ['%'] = 051245, ['\''] = 022000, [','] = 000024 };
static const uint8_t WIDE[3][5] = { {17, 27, 21, 17, 17}, {17, 25, 21, 19, 17}, {17, 17, 21, 27, 17} };
static int wide_(char c) { return c == 'M' ? 0 : (c == 'N' ? 1 : (c == 'W' ? 2 : -1)); }
static int text_w(const char *s) { int w = -1; for (; *s; ++s) w += wide_(*s) >= 0 ? 6 : (*s == ' ' ? 3 : 4); return w; }
static void px(uint8_t *fb, int x, int y, bool on) { if (x >= 0 && y >= 0 && x < PB_W && y < PB_H) span(fb, y, x, x, on); }
static void text(uint8_t *fb, int x, int y, const char *s, bool on)
{
    for (; *s; ++s) {
        const int w = wide_(*s);
        for (int j = 0; j < 5; ++j) {
            if (w >= 0) { for (int i = 0; i < 5; ++i) if (WIDE[w][j] & (16 >> i)) px(fb, x + i, y + j, on); }
            else if ((uint8_t)*s < sizeof(FNT) / sizeof(FNT[0])) for (int i = 0; i < 3; ++i) if ((FNT[(uint8_t)*s] >> ((4 - j) * 3)) & (4 >> i)) px(fb, x + i, y + j, on);
        }
        x += w >= 0 ? 6 : (*s == ' ' ? 3 : 4);
    }
}
static void note(pb_t *g, const char *s) { (void)strncpy(g->toast, s, sizeof(g->toast) - 1); g->toast_ms = g->now; }
static uint32_t rnd(pb_t *g, uint32_t n) { g->rnd ^= g->rnd << 13; g->rnd ^= g->rnd >> 17; g->rnd ^= g->rnd << 5; return g->rnd % n; }
static void num(char *o, int v) { char t[8]; int n = 0; do { t[n++] = (char)('0' + (v % 10)); v /= 10; } while (v && n < 7); while (n) *o++ = t[--n]; *o = 0; }

/* ---------------------------------------------------------------- lights */
static void led(pb_t *g, int i, float r, float gr, float b) { g->leds[i][0] = (uint8_t)clampf(r, 0, 255); g->leds[i][1] = (uint8_t)clampf(gr, 0, 255); g->leds[i][2] = (uint8_t)clampf(b, 0, 255); }
static void rainbow(float h, float *c) { for (int i = 0; i < 3; ++i) { const float x = fmd((h * 6) + (i == 0 ? 0 : (i == 1 ? 4.0f : 2.0f)), 6); c[i] = 255 * clampf(absf(x - 3) - 1, 0, 1); } }
static const uint8_t ORD[PB_LEDS] = { 2, 3, 4, 5, 1, 0, 8, 7, 6 };      /* each light's place going round */
static void lights_dim(pb_t *g, float r, float gr, float b, float v) { for (int i = 0; i < PB_LEDS; ++i) led(g, i, r * v, gr * v, b * v); }
/* since: ms since the last thump; big: how hard it was (0 to 1); n: which thump. The patterns move around him, and the
   colours come from the whole wheel: never white, and never the same for long. Only the first pattern lights everything at
   once, and that's never more than three times a second */
enum { L_PUNCH = 0, L_CHASE, L_SIDES, L_METER, L_TWINKLE, L_PINGPONG, L_WIPE, L_MEET, L_TWINS, L_COUNT };
enum { C_PAIR = 0, C_STEP, C_RING, C_DRIFT, C_COUNT };
static void lights_dance(pb_t *g, int pat, float b, float since, float big, int n)
{
    float f = maxf(0, 1 - (since / 320)); f *= f * big;
    const float u = frac(b); const int bi = (int)floorf(b);
    const float bass = clampf((g->lp2 / maxf(.3f, g->level) * .75f) - .2f, 0, 1.1f), eye = 4 - (4 * cs(b * .5f));
    const uint32_t tw = (uint32_t)(int32_t)floorf(b * (g->bpm > 90 ? 1 : 2));
    for (int i = 0; i < PB_LEDS; ++i) {
        const int o = ORD[i], side = o > 5; const float at = (float)o / 9; float v, m, c[3];
        switch (pat) {
        case L_CHASE: { const float d = fmd((b * .5f) - at, 1), t = maxf(0, 1 - (d * 2.1f)); v = maxf(t * t, .45f * f) + .12f; m = d * 1.5f; break; }
        case L_SIDES: { const bool on = (bi & 1) == side; const float t = 1 - (u * .75f); v = on ? t * t : .1f + (.25f * f); m = (float)side; break; }
        case L_METER: { const float h = side ? (float)(o - 6) / 2 : (float)(5 - o) / 5; v = bass > h ? 1 : .1f; m = h; break; }
        case L_TWINKLE: { uint32_t r = ((tw * 9U) + (uint32_t)o + 1U) * 2654435761U; r ^= r >> 15; const float t = 1 - frac(b * (g->bpm > 90 ? 1 : 2)); v = (r & 7) > 2 ? maxf(t, .12f) : .12f; m = (float)(r >> 4 & 3) * .5f; break; }
        case L_PINGPONG: { const float t = maxf(0, 1 - (absf((float)o - eye) * .4f)); v = maxf(t * t, .4f * f) + .1f; m = (float)(bi & 1); break; }
        case L_WIPE: { const float d = (u * 1.6f) - at; v = d > 0 ? maxf(.35f, 1 - d) : .35f; m = (float)((bi + (d > 0)) & 3) * .75f; break; }       /* a new colour floods round him on each beat */
        case L_MEET: { const float y = side ? (float)(8 - o) / 2 : (float)o / 5, t = maxf(0, 1 - (absf(y - u) * 1.7f)); v = maxf(t, y > .6f ? f : 0) + .1f; m = y; break; }       /* down both sides, and they meet on the beat */
        case L_TWINS: { const float t = maxf(0, 1 - (fmd((b * .5f) - at, .5f) * 3.4f)); v = maxf(t * t, .3f * f) + .1f; m = fmd((b * .5f) - at, 1) < .5f ? 0 : 1; break; }        /* two, chasing each other */
        default: v = .14f + (.86f * f); m = (float)((o + n) & 1); break;
        }
        float h = g->hue + (m * g->spread);
        if (g->lights == 1) h = (b / 8) + at;
        else if (g->colours == C_STEP) h += (float)(bi & 7) * .29f; else if (g->colours == C_RING) h = g->hue + at + (b / 8); else if (g->colours == C_DRIFT) h += b * .06f;
        rainbow(h, c); led(g, i, c[0] * v, c[1] * v, c[2] * v);
    }
}
/* a pattern he hasn't used lately */
static void new_pattern(pb_t *g)
{
    uint8_t p = 0; for (int i = 0; i < 12; ++i) { p = (uint8_t)rnd(g, L_COUNT); if (p != g->last_pats[0] && p != g->last_pats[1] && p != g->last_pats[2]) break; }
    g->last_pats[2] = g->last_pats[1]; g->last_pats[1] = g->last_pats[0]; g->last_pats[0] = g->pat = p;
}
/* new colours: well away from the last ones */
static void recolour(pb_t *g)
{
    static const float S[4] = {.5f, .33f, .2f, .42f};
    g->hue = frac(g->hue + .22f + ((float)rnd(g, 56) / 100)); g->spread = S[rnd(g, 4)]; g->colours = (uint8_t)((g->colours + 1 + rnd(g, C_COUNT - 1)) % C_COUNT);
}

/* ---------------------------------------------------------------- the title: a boom box whose O's are speakers */
static void box(uint8_t *fb, int x, int y, int w, int h, bool on) { for (int j = 0; j < h; ++j) span(fb, y + j, x, x + w - 1, on); }
static void speaker(uint8_t *fb, float x, float y, float r, float k)
{
    const xf_t id = { .ca = 1, .z = 1, .wide = 1 }; const ctx_t c = { fb, NULL, &id }; pt_t q[30]; r += k * 1.2f;
#define RG(R, ON) fill_(fb, q, ring(q, 30, x, y, (R), (R), 0), ON)
    (void)c; RG(r, true); RG(r - 2.4f, false); RG(r - 4 + (k * 1.2f), true); RG(r - 5.4f + (k * 1.2f), false); RG(2.2f + (k * 1.6f), true);
}
static void bigletter(uint8_t *fb, char l, int x, int y, int w, int h, int t)
{
    const pt_t O = { (float)x, (float)y };
    if (l == 'P' || l == 'B') {
        box(fb, x, y, t, h, true); box(fb, x, y, w - 2, 3, true); box(fb, x, y + (h / 2) - 1, w - 2, 3, true); box(fb, x + w - t, y + 2, t, (h / 2) - 2, true);
        if (l == 'B') { box(fb, x, y + h - 3, w - 2, 3, true); box(fb, x + w - t, y + (h / 2) + 1, t, (h / 2) - 2, true); }
    } else if (l == 'M') {
        box(fb, x, y, t, h, true); box(fb, x + w - t, y, t, h, true);
        const float W = (float)w, T = (float)t; const pt_t a[4] = { {O.x + T - 1, O.y}, {O.x + T + 3, O.y}, {O.x + (W / 2) + 2, O.y + 13}, {O.x + (W / 2) - 2, O.y + 13} }, b[4] = { {O.x + W - T + 1, O.y}, {O.x + W - T - 3, O.y}, {O.x + (W / 2) - 2, O.y + 13}, {O.x + (W / 2) + 2, O.y + 13} };
        fill_(fb, a, 4, true); fill_(fb, b, 4, true);
    } else if (l == 'X') {
        const float W = (float)w, H = (float)h, T = (float)t + 1; const pt_t a[4] = { O, {O.x + T, O.y}, {O.x + W, O.y + H}, {O.x + W - T, O.y + H} }, b[4] = { {O.x + W - T, O.y}, {O.x + W, O.y}, {O.x + T, O.y + H}, {O.x, O.y + H} };
        fill_(fb, a, 4, true); fill_(fb, b, 4, true);
    }
    /* a thin groove down each upright: the boom box look */
    if (l != 'X') { box(fb, x + (t / 2), y + 4, 1, h - 8, false); if (l == 'M') box(fb, x + w - 1 - (t / 2), y + 4, 1, h - 8, false); }
}
#define TITLE_MS 6400
static void title(pb_t *g, uint32_t t)
{
    uint8_t *fb = g->fb; const float b = (float)t / 480.0f, k = t > 480 ? hit(b, 2.2f) : 0;           /* 125 beats a minute */
    for (int x = 0; x < PB_W; ++x) { px(fb, x, 0, true); px(fb, x, PB_H - 1, true); }
    for (int y = 0; y < PB_H; ++y) { px(fb, 0, y, true); px(fb, PB_W - 1, y, true); }
    /* bulbs run round inside the border: 60 of them, in a chase that steps on every half beat */
    const int step = (int)(b * 2);
    for (int i = 0; i < 60; ++i) {
        int x, y; if (i < 21) { x = 3 + (i * 6); y = 3; } else if (i < 30) { x = 123; y = 3 + ((i - 20) * 6); } else if (i < 51) { x = 123 - ((i - 30) * 6); y = 59; } else { x = 3; y = 59 - ((i - 50) * 6) + 2; }
        if (i >= 21 && i < 30) y = 3 + ((i - 20) * 56 / 10);
        if (i >= 51) y = 59 - ((i - 50) * 56 / 10);
        const bool lit = ((i + step) % 3) == 0 || (g->drop); if (lit) box(fb, x, y, 2, 2, true); else px(fb, x, y, true);
    }
    const int up = t < 240 ? (int)((240 - t) / 8) : 0, dn = t < 720 ? (int)((720 - (t < 480 ? 480 : t)) / 8) : 0;
    bigletter(fb, 'P', 11, 9 - up, 20, 23, 6); speaker(fb, 45, 20.5f - (float)up, 12, k); speaker(fb, 72, 20.5f - (float)up, 12, k); bigletter(fb, 'M', 87, 9 - up, 29, 23, 6);
    if (t >= 480) { bigletter(fb, 'B', 36, 37 + dn, 18, 18, 5); speaker(fb, 66, 46 + (float)dn, 9.5f, k); bigletter(fb, 'X', 78, 37 + dn, 18, 18, 5); }
    if (t >= 960) for (int s = 0; s < 2; ++s) for (int i = 0; i < 5; ++i) {                              /* level meters either side */
        pb_face_t e = BASE; eqs(&e, b + ((float)i * .31f)); const int h = 2 + (int)(e.eq[i] * 15); const int x = s ? 117 - (i * 4) : 8 + (i * 4);
        for (int y = 0; y < h; y += 3) box(fb, x - (s ? 2 : 0), 53 - y, 3, 2, true);
    }
    /* and at the end, somebody's shades land on the speakers */
    if (t > 4320) {
        const float x = ease((float)(t - 4320) / 480); pb_face_t p = BASE;
        xf_t f = { .ca = 1, .wide = 1, .z = .54f, .dx = -5.5f, .dy = -5.6f - (40 * (1 - x)) }; p.gl = t > 4800 ? -.3f + (minf(1, (float)(t - 4800) / 500) * .65f) : -.3f; p.pair = PAIR_CLASSIC;
        draw_glasses(fb, &p, &f);
    }
    for (int i = 0; i < PB_LEDS; ++i) { float c[3]; rainbow(((float)ORD[i] / 9) - (b / 4), c); const float v = ((ORD[i] + step) % 3 == 0 ? .95f : .15f) * (.45f + (.55f * k)); led(g, i, c[0] * v, c[1] * v, c[2] * v); }
}

/* ---------------------------------------------------------------- what he does to each rhythm */
typedef struct { uint8_t pair, na, a[7], nd, d[6]; } taste_t;
static const taste_t TASTE[ST_COUNT] = {
    [ST_BEAT] = {PAIR_CLASSIC, 7, {F_SMIRK, F_SING, F_SMILE, F_LIPBITE, F_COOLNOD, F_BUBBLE, F_WINK}, 6, {D_NOD, D_TWOSTEP, D_CORNERS, D_BOUNCE, D_NECK, D_WAVE}},
    [ST_HOUSE] = {PAIR_SHUTTER, 6, {F_SMILE, F_DUCK, F_LIPBITE, F_ROCKOUT, F_SMIRK, F_WHISTLE}, 6, {D_BOUNCE, D_TWOSTEP, D_CORNERS, D_NECK, D_ROLL, D_NOD}},
    [ST_ROCK] = {PAIR_CLASSIC, 5, {F_ROCKOUT, F_TONGUE, F_BASSFACE, F_SCREAM, F_LIPBITE}, 5, {D_HEADBANG, D_KICKS, D_HEADBANG, D_CORNERS, D_BOUNCE}},
    [ST_HIPHOP] = {PAIR_CLASSIC, 7, {F_LIPBITE, F_BASSFACE, F_COOLNOD, F_SMIRK, F_BUBBLE, F_WINK, F_DUCK}, 6, {D_KICKS, D_CORNERS, D_LEAN, D_NOD, D_POP, D_WAVE}},
    [ST_LATIN] = {PAIR_HEART, 6, {F_SMILE, F_INLOVE, F_KISS, F_DUCK, F_SING, F_WINK}, 5, {D_TWOSTEP, D_ROLL, D_SHIMMY, D_KICKS, D_WAVE}},
    [ST_DNB] = {PAIR_VISOR, 5, {F_ROCKOUT, F_BASSFACE, F_SMIRK, F_SCREAM, F_TONGUE}, 5, {D_HEADBANG, D_ROBOT, D_BOUNCE, D_SHIMMY, D_KICKS}},
    [ST_TRAP] = {PAIR_SHUTTER, 6, {F_BASSFACE, F_COOLNOD, F_LIPBITE, F_SMIRK, F_DUCK, F_TONGUE}, 6, {D_KICKS, D_LEAN, D_POP, D_CORNERS, D_ROBOT, D_NECK}},
    [ST_WALTZ] = {PAIR_HEART, 5, {F_SING, F_CHILL, F_WHISTLE, F_SMILE, F_INLOVE}, 3, {D_WAVE, D_ROLL, D_TWOSTEP}},
    [ST_COUNTRY] = {PAIR_CLASSIC, 6, {F_SMILE, F_WHISTLE, F_SMIRK, F_WINK, F_SING, F_TONGUE}, 5, {D_TWOSTEP, D_KICKS, D_NOD, D_BOUNCE, D_WAVE}},
};
static uint8_t pick_new(pb_t *g, const uint8_t *from, int n, uint8_t *last, int keep)
{
    uint8_t a = from[0];
    for (int i = 0; i < 12; ++i) { a = from[rnd(g, (uint32_t)n)]; bool used = false; for (int j = 0; j < keep; ++j) used |= last[j] == a; if (!used) break; }
    for (int j = keep - 1; j > 0; --j) last[j] = last[j - 1];
    last[0] = a; return a;
}
static uint8_t next_act(pb_t *g) { return pick_new(g, TASTE[g->style].a, TASTE[g->style].na, g->last_acts, 4); }
/* every fourth move is the one that's all his: the Poom Bop */
static uint8_t next_dance(pb_t *g, uint16_t which) { return (which & 3) == 3 ? (uint8_t)D_BOP : pick_new(g, TASTE[g->style].d, TASTE[g->style].nd, g->last_dances, 2); }
static void change_glasses(pb_t *g, uint8_t to, int64_t land_us, int64_t now, int32_t len)
{
    if (to == g->pair || g->swap_len) return;
    g->next_pair = to; g->how = (uint8_t)rnd(g, SW_COUNT); g->swap_len = len; g->swap_us = land_us - len; if (g->swap_us < now) g->swap_us = now;
}
/* one pair for each kind of song. If he can't name the rhythm, he goes by its speed */
static uint8_t wants(const pb_t *g)
{
    if (g->style == ST_BEAT) return g->bpm < 100 ? PAIR_CLASSIC : (g->bpm < 138 ? PAIR_SHUTTER : PAIR_VISOR);
    return TASTE[g->style].pair;
}

/* ---------------------------------------------------------------- the only thing he ever asks for */
static const char *const SAY[] = {"CRANK UP THE BASS!", "TURN IT UP!", "I CAN'T FEEL THE BASS", "LOUDER, PLEASE!", "MORE BASS!"};
static void say_(pb_t *g, const char *s) { g->line = s; g->say_ms = g->now; g->say_len = (uint16_t)(1300 + (strlen(s) * 65)); }
static void ask_for_bass(pb_t *g)
{
    if (g->line && g->now - g->say_ms < 13000) return;
    say_(g, g->no_chip ? "MOTION CHIP ERROR" : SAY[g->said]); g->said = (uint8_t)((g->said + 1) % (sizeof(SAY) / sizeof(SAY[0])));
}

void pb_init(pb_t *g, uint32_t seed, uint32_t now_ms)
{
    (void)memset(g, 0, sizeof(*g)); sin_init(); beat_init(g);
    g->rnd = seed | 1U; g->now = g->open_ms = g->scene_ms = now_ms; g->title = true; g->shown = BASE; g->up_sign = 0; g->act = g->act_next = g->mid = F_SMIRK; g->want = PAIR_NONE; g->scene = 255;
    g->moved_ms = now_ms;
}
void pb_press(pb_t *g, uint8_t b, uint32_t now)
{
    g->press_ms = now;
    if (g->title) { g->title = false; g->scene_ms = now; if (b != PB_B) return; }
    if (g->leave_ms && (now - g->leave_ms) < 2500) { if (b == PB_B) { g->quit = true; return; } g->leave_ms = 0; }
    switch (b) {
    case PB_B: g->leave_ms = now; break;
    case PB_UP: g->lights = (uint8_t)((g->lights + 1) % 3); { static const char *const n[3] = {"LIGHTS: PARTY", "LIGHTS: RAINBOW", "LIGHTS: OFF"}; note(g, n[g->lights]); } break;
    case PB_DOWN: g->feel_view = !g->feel_view; break;
    default: break;                                          /* he does the rest by himself */
    }
}

/* ---------------------------------------------------------------- being held, and dancing with you */
void pb_gyro(pb_t *g, const float d[3])
{
    float m = 0; for (int i = 0; i < 3; ++i) { g->gyro[i] = d[i]; m += d[i] * d[i]; }
    g->gyro_rms += (m - g->gyro_rms) * .12f;
}
static void body(pb_t *g, float dt)
{
    const uint32_t now = g->now; float e = 0;
    float s[6] = { g->slow[0] - g->grav[0], g->slow[1] - g->grav[1], g->slow[2] - g->grav[2], g->gyro[0] * 1.5f, g->gyro[1] * 1.5f, g->gyro[2] * 1.5f };
    int top = 0;
    for (int i = 0; i < 6; ++i) { if (i < 3) e += s[i] * s[i]; g->axis_e[i] += ((s[i] * s[i]) - g->axis_e[i]) * .03f; if (g->axis_e[i] > g->axis_e[top]) top = i; }
    if (g->axis_e[top] > g->axis_e[g->axis] * 1.5f) g->axis = (uint8_t)top;
    g->move_rms += (e - g->move_rms) * .12f;
    const float mv = sqrtf(g->move_rms), gy = sqrtf(g->gyro_rms); const bool moving = mv > 24 || gy > 9, calm = mv < 9 && gy < 3.5f;
    if (now - g->press_ms < 350) { g->moved_ms = g->held ? now : g->moved_ms; }           /* a button press isn't a hug */
    else if (g->tapped_ms && now - g->tapped_ms < 900 && !g->held) { /* that was a tap */ }
    else if (moving) { if (!g->held && now - g->still_ms > 450) { g->held = true; g->held_ms = now; g->danced_ms = 0; g->pk_n = 0; } g->moved_ms = now; }
    if (!moving) g->still_ms = now;
    if (g->held && !calm) g->moved_ms = now;
    if (g->held && now - g->moved_ms > 1300) { g->held = false; g->put_ms = now; g->on_n = 0; g->thinking = false; g->agree = 0; g->dancing = false; }  /* start feeling afresh */
    /* which way up */
    const float z = g->grav[2]; if (!g->up_sign && absf(z) > 600 && g->on_n > 60) g->up_sign = z > 0 ? 1 : -1;
    if ((now - g->press_ms) < 100 && absf(z) > 700) g->up_sign = z > 0 ? 1 : -1;
    const bool fd = g->up_sign && (z * (float)g->up_sign) < -800 && !g->held; if (!fd) g->down_ms = now; g->face_down = fd && now - g->down_ms > 900;
    /* spinning, shaking, falling, being tapped */
    if (gy > 260) { if (now - g->spin_ms > 1100) g->dizzy_ms = now; } else g->spin_ms = now;
    float a2 = 0; for (int i = 0; i < 3; ++i) a2 += g->slow[i] * g->slow[i];
    if (a2 > 250.0f * 250.0f) g->free_ms = now;
    if (g->peak_hi > 1500 && g->held) { if (now - g->shake_ms[g->shake_i] > 90) { g->shake_i = (uint8_t)((g->shake_i + 1) % 6); g->shake_ms[g->shake_i] = now; if (g->shake_ms[(g->shake_i + 1) % 6] && now - g->shake_ms[(g->shake_i + 1) % 6] < 1300) g->dizzy_ms = now; } }
    if (g->peak_hi > 330 && !g->held && absf(g->grav[2]) > 0 && now - g->press_ms > 400 && now - g->tapped_ms > 1500 && now - g->put_ms > 800 && now - g->open_ms > 3000) { g->tapped_ms = now; if (!g->locked) { g->on_n = 0; g->thinking = false; g->agree = 0; } }
    g->peak_hi = 0;
    /* your beat: the tops of the biggest movement */
    g->mv_lp += (s[g->axis] - g->mv_lp) * minf(1, dt * 14); const float v = g->mv_lp; g->mv_amp = maxf(absf(v), g->mv_amp - (g->mv_amp * dt * .7f));
    if (g->held && g->mv_prev > v && g->mv_prev >= g->mv_prev2 && g->mv_prev > g->mv_amp * .5f && g->mv_amp > 45) {
        if (!g->pk_n || now - g->pk_ms[g->pk_n - 1] > 240) { if (g->pk_n == 6) { for (int i = 1; i < 6; ++i) g->pk_ms[i - 1] = g->pk_ms[i]; g->pk_n = 5; } g->pk_ms[g->pk_n++] = now; }
    }
    g->mv_prev2 = g->mv_prev; g->mv_prev = v;
    if (g->pk_n && now - g->pk_ms[g->pk_n - 1] > 2900) { g->pk_n = 0; g->dancing = false; }
    if (g->pk_n >= 4) {
        const float m = (float)(g->pk_ms[g->pk_n - 1] - g->pk_ms[0]) / (float)(g->pk_n - 1); float w = 0;
        for (int i = 1; i < g->pk_n; ++i) w = maxf(w, near_((float)(g->pk_ms[i] - g->pk_ms[i - 1]), m));
        if (w < .38f && m > 240 && m < 2700) { if (!g->dancing) g->danced_ms = now; g->dancing = true; g->your_bpm = 60000 / m; } else if (w > .7f) g->dancing = false;
    }
    if (!g->held) g->dancing = false;
    g->hype = clampf(g->hype + (dt * (g->dancing ? clampf(g->mv_amp / 2500, .03f, .14f) : -.08f)), 0, 1);
}
/* how many of your bounces ago the last one was, as beats that keep rolling */
static float your_beat(const pb_t *g) { if (!g->pk_n) return 0; const float m = 60000 / maxf(30, g->your_bpm), f = (float)(g->now - g->pk_ms[g->pk_n - 1]) / m; return (float)((g->pk_ms[g->pk_n - 1] - g->held_ms) / (uint32_t)m) + minf(f, 1.0f); }

enum { SC_TITLE = 0, SC_DIZZY, SC_WHOA, SC_TAPPED, SC_PICKED, SC_HELD, SC_DANCEWITH, SC_PUTDOWN, SC_HOLD, SC_DROP, SC_DANCE, SC_STOP, SC_HEARD, SC_IDLE, SC_ASLEEP };

void pb_tick(pb_t *g, int64_t now_us)
{
    const uint32_t now = (uint32_t)(now_us / 1000); const float dt = clampf((float)(now - g->now) / 1000, .001f, .2f); g->now = now;
    (void)memset(g->fb, 0, sizeof(g->fb)); (void)memset(g->leds, 0, sizeof(g->leds));
    if (g->title) { const uint32_t t = now - g->open_ms; if (t >= TITLE_MS) { g->title = false; g->scene_ms = now; } else { title(g, t); g->peak_hi = 0; g->stop_ms = now; return; } }
    body(g, dt);
    const int64_t show = now_us + 18000;                         /* the screen takes a moment to change */
    const bool bass = g->level > (g->floor_ * (g->scene == SC_HEARD || g->locked ? 1.2f : 1.45f)) + 0.1f;
    /* ---- is the music still there? ---- */
    float bt = 0; int bar = 4; int32_t B = 500000;
    if (g->locked) {
        B = beat_us(g); bar = STY[g->style].beats; bt = (float)((double)(show - g->t0_us) / B);
        const uint32_t beat_ms = (uint32_t)(B / 1000);
        if (!g->hold && !g->held) g->usual += (g->level - g->usual) * minf(1, dt * (g->usual < g->level ? .8f : .12f));
        const bool gone = !g->held && (!bass || g->level < g->usual * .30f);
        if (!gone) g->stop_ms = now;
        if (g->held) { g->stop_ms = now; if (now - g->held_ms > 45000) g->locked = false; }
        if (gone && !g->hold && now - g->stop_ms > beat_ms * 2 && now_us - g->locked_us > 6000000LL) { g->hold = true; g->hold_ms = now; }
        if (g->hold && !gone) { g->hold = false; if (now - g->hold_ms > beat_ms) { g->drop = true; g->drop_ms = now; g->phrase = -1; } }
        if (g->hold && now - g->hold_ms > beat_ms * 20) { g->hold = g->locked = false; g->stopped = true; g->stop_ms = now; g->usual = 0; g->on_n = 0; g->thinking = false; }
        if (gone && !g->hold && now_us - g->locked_us <= 6000000LL && now - g->stop_ms > 5000) { g->locked = false; g->on_n = 0; g->thinking = false; }
        if (g->drop && now - g->drop_ms > beat_ms * 16) g->drop = false;
    } else { g->hold = g->drop = false; if (g->stopped && now - g->stop_ms > 6500) g->stopped = false; }
    /* ---- which scene ---- */
    uint8_t sc = SC_IDLE;
    if (now - g->dizzy_ms < 3200 && g->dizzy_ms) sc = SC_DIZZY;
    else if (now - g->free_ms > 130 && g->held) sc = SC_WHOA;
    else if (g->tapped_ms && now - g->tapped_ms < 900) sc = SC_TAPPED;
    else if (g->held) sc = g->dancing ? SC_DANCEWITH : (now - g->held_ms < 1300 ? SC_PICKED : SC_HELD);
    else if (g->danced_ms && now - g->put_ms < 3600) sc = SC_PUTDOWN;
    else if (g->face_down) sc = SC_ASLEEP;
    else if (g->hold) sc = SC_HOLD; else if (g->drop && g->locked) sc = SC_DROP; else if (g->locked) sc = SC_DANCE;
    else if (g->stopped) sc = SC_STOP; else if (bass) sc = SC_HEARD;
    else if (now - g->scene_ms > 75000 && g->scene == SC_IDLE) sc = SC_ASLEEP; else if (g->scene == SC_ASLEEP && !g->face_down) sc = SC_ASLEEP;
    if (sc != g->scene) {
        if (sc == SC_DANCE || sc == SC_DROP || sc == SC_DANCEWITH) { g->phrase = -1; recolour(g); }
        g->scene = sc; g->scene_ms = now;
    }
    if (g->locked || g->held || g->level > g->floor_ * 3) g->faint_ms = now;
    const float st = (float)(now - g->scene_ms) / 1000, ib = st * 1.6f;       /* a slow clock for when there's no beat */
    pb_face_t f = BASE; f.pair = g->pair;
    const int fast = g->bpm > 110 ? 2 : 1;
    float b = bt; if (g->locked && (g->style == ST_TRAP || g->style == ST_DNB || g->bpm > 155)) b = bt / 2;
    /* the rhythm's own thumps: how long since the last one, and how big it was */
    float ago = 999, big = 0, kick = 0; int hitn = 0;
    if (g->locked) {
        const style_t *sy = &STY[g->style]; const float pos = fmd(bt, (float)bar) * (float)sy->steps / (float)bar; hitn = sy->n - 1; ago = pos + (float)sy->steps - sy->at[hitn];
        for (int i = 0; i < sy->n; ++i) if (sy->at[i] <= pos) { hitn = i; ago = pos - sy->at[i]; }
        ago *= (float)B * (float)bar / (float)sy->steps / 1000; kick = maxf(0, 1 - (ago / 330)); kick *= kick * sy->g[hitn];
        big = sy->g[hitn] * clampf(.5f + (.5f * g->level / maxf(.2f, g->usual)), .5f, 1);
    }
    const float felt = (float)(now - g->kick_ms); float fk = maxf(0, 1 - (felt / 300)); fk *= fk;      /* a thump he just felt */
    switch (sc) {
    case SC_DIZZY: act(&f, F_DIZZY, st * 3); for (int i = 0; i < PB_LEDS; ++i) { float c[3]; rainbow(((float)ORD[i] / 9) + (st * .5f), c); led(g, i, c[0] * .25f, c[1] * .25f, c[2] * .25f); } break;
    case SC_WHOA: act(&f, F_WHOA, 0.5f); f.o = 13; f.dy = 0; f.eyey = -1; lights_dim(g, 0, 160, 255, .5f); break;
    case SC_TAPPED: act(&f, F_WHOA, st * 2.2f); f.dy = -9 * sn(minf(.5f, st * .9f)); lights_dim(g, 255, 200, 120, .5f * (1 - st)); break;
    case SC_PICKED: act(&f, F_WHOA, st * 2); f.pup = 1.1f; f.o = 7; lights_dim(g, 255, 140, 40, .35f); break;
    case SC_HELD: { static const uint8_t a[4] = {F_CURIOUS, F_SMILE, F_WINK, F_SIDEEYE}; act(&f, a[(int)(st / 4) & 3], ib); f.dy *= .4f; f.dx += clampf((g->slow[1] - g->grav[1]) * .05f, -8, 8); lights_dim(g, 255, 120, 30, .16f + (.05f * sn(st / 2))); break; }
    case SC_DANCEWITH: {                                            /* he moves the way you move, when you move */
        const float y = your_beat(g); const bool slow = g->your_bpm < 76, gentle = g->mv_amp < 130;
        const bool together = g->locked && !slow && (near_(g->your_bpm, g->bpm) < .07f || near_(g->your_bpm * 2, g->bpm) < .07f);
        const int turn = (int)((now - g->danced_ms) / 5200);
        if (slow) { static const uint8_t a[3] = {F_SLOWDANCE, F_INLOVE, F_KISS}; act(&f, a[turn % 3], y); dance(&f, D_NOD, 0, 0, 0); f.rot = 10 * cs(y); f.dx = 9 * cs(y); f.yaw = 8 * cs(y - .1f); }
        else {
            static const uint8_t soft[4] = {F_SMILE, F_SING, F_WHISTLE, F_WINK}, hard[4] = {F_ROCKOUT, F_LIPBITE, F_TONGUE, F_BASSFACE}, wild[3] = {F_ROCKOUT, F_SCREAM, F_TONGUE}, ds[3] = {D_NOD, D_TWOSTEP, D_CORNERS}, dh[4] = {D_BOUNCE, D_HEADBANG, D_TWOSTEP, D_SHIMMY};
            act(&f, together && turn % 2 ? F_INLOVE : (g->hype > .8f ? wild[turn % 3] : (gentle ? soft[turn & 3] : hard[turn & 3])), y);
            dance(&f, gentle ? ds[turn % 3] : dh[turn & 3], y, .75f + (.5f * g->hype), fk);
        }
        const uint32_t since = now - g->pk_ms[g->pk_n ? g->pk_n - 1 : 0]; if (turn != g->turn_seen) { g->turn_seen = turn; recolour(g); }
        lights_dance(g, slow ? (turn & 1 ? L_MEET : L_PINGPONG) : (int)(turn % L_COUNT), y, (float)since, .6f + (.4f * maxf(g->hype, clampf(g->mv_amp / 500, 0, 1))), g->pk_n & 1);
        break; }
    case SC_PUTDOWN: act(&f, st < 1.6f ? F_HEARTEYES : F_KISS, ib); if (st >= 1.6f) { f.w = st < 2.5f ? 3 : 16; f.c = st < 2.5f ? 0 : 6; f.o = st < 2.5f ? 3.4f : 0; } lights_dim(g, 255, 20, 70, .3f * maxf(0, 1 - (st / 3.6f))); break;
    case SC_HOLD: { const float q = (float)(now - g->hold_ms) / ((float)B / 1000); act(&f, F_HOLD, q);
        for (int i = 0; i < PB_LEDS; ++i) { const float t = fmd((q * minf(1.5f, .3f + (q * .07f))) - ((float)ORD[i] / 9), 1), v = minf(1, .25f + (q * .06f)) * (1 - t) * (1 - t); float c[3]; rainbow(g->hue + (q * .05f), c); led(g, i, c[0] * v, c[1] * v, c[2] * v); }       /* it winds up */
        break; }
    case SC_DROP: { static const uint8_t a[4] = {F_SCREAM, F_ROCKOUT, F_LIPBITE, F_TONGUE}, d[4] = {D_HEADBANG, D_BOUNCE, D_TWOSTEP, D_HEADBANG}; const int q = (int)((now - g->drop_ms) / ((uint32_t)B / 250)) & 3; act(&f, a[q], b); dance(&f, d[q], b, 1.25f, kick); lights_dance(g, q & 1 ? L_CHASE : L_PUNCH, b, frac(b) * (float)B / 1000, 1, 0); break; }
    case SC_DANCE: {
        const int len = (b == bt ? 2 : 4) * bar; const int32_t ph = (int32_t)floorf(bt / (float)len); const float half = b == bt ? 1 : .5f, in = bt - ((float)ph * (float)len), left = (float)len - in, chg = g->bpm > 110 ? .5f : .34f;
        if (g->phrase == -1 || ph != g->phrase) {
            if (g->phrase == -1) { g->act_next = next_act(g); g->dance_next = g->phrases ? next_dance(g, g->phrases) : TASTE[g->style].d[0]; }
            g->phrase = ph; g->phrases++; g->act = g->act_next; g->mid = next_act(g); g->act_next = next_act(g); g->dance = g->dance_next; g->dance_next = next_dance(g, g->phrases); new_pattern(g); recolour(g);
        }
        /* he starts small, and gets into it as he learns the song */
        const float into = clampf((float)(now_us - g->locked_us) / ((float)B * 16), 0, 1), size = (.7f + (.35f * into)) * clampf(.8f + (.2f * g->level / maxf(.2f, g->usual)), .85f, 1.1f);
        const bool second = in >= (float)len / 2; if (second != g->half) { g->half = second; if (second) recolour(g); }       /* new colours every four beats */
        act(&f, second ? g->mid : g->act, b);
        if (second && in < ((float)len / 2) + .3f) { pb_face_t o = BASE; o.pair = g->pair; act(&o, g->act, b); blend(&f, &o, &f, ease((in - ((float)len / 2)) / .3f)); }
        dance(&f, g->dance, in * half, size, kick);
        if (left < chg) { pb_face_t n = BASE; n.pair = g->pair; act(&n, g->act_next, b); dance(&n, g->dance_next, -left * half, size, kick); blend(&f, &f, &n, ease(1 - (left / chg))); }
        lights_dance(g, g->pat, bt, ago, big, hitn);
        break; }
    case SC_STOP: act(&f, st < 3 ? F_SAD : (st < 5 ? F_SIDEEYE : F_SAD), ib); lights_dim(g, 0, 40, 255, .35f * maxf(0, 1 - (st / 6))); break;
    case SC_HEARD: {                                                /* no beat yet, so he nods along to each thump as it lands */
        act(&f, st < 1 ? F_CURIOUS : F_COOLNOD, ib); dance(&f, D_NOD, 0, 0, 0); f.pit = (15 * fk) - 2; f.sq = .09f * fk; f.yaw = (g->kicks & 2) ? 6 : -6; f.rot = f.yaw * .4f; f.brow -= 2 * fk;
        if (g->kicks != g->kick_seen) { g->kick_seen = g->kicks; g->hue = frac(g->hue + .15f); } lights_dance(g, (g->kicks >> 2) & 1 ? L_SIDES : L_PUNCH, (float)g->kicks, felt, .9f, g->kicks & 1);
        if (now - g->faint_ms > 8000) ask_for_bass(g);                /* he's felt something for a while, but too faintly to make it out */
        break; }
    case SC_ASLEEP: act(&f, F_ASLEEP, ib); lights_dim(g, 10, 20, 120, .06f + (.05f * sn(st / 6))); break;
    default: { static const uint8_t a[6] = {F_BORED, F_BORED, F_EYEROLL, F_BORED, F_SIDEEYE, F_YAWN}; act(&f, a[(int)(st / 5) % 6], ib); if (st > 3 && !g->face_down) ask_for_bass(g); lights_dim(g, 20, 60, 255, .12f + (.07f * sn(st / 3))); break; }
    }
    if (g->scene == SC_ASLEEP && !g->face_down && (bass || now - g->press_ms < 200 || now - g->tapped_ms < 200)) { g->scene = 254; }
    /* ---- glasses ---- */
    /* he picks one pair for a song, once he's been sure what kind it is for a while, and then he leaves them alone */
    const uint8_t w = g->locked ? wants(g) : g->pair; if (w != g->want) { g->want = w; g->want_ms = now; }
    if (!g->worn && !g->swap_len && sc == SC_DANCE && now - g->want_ms > 8000 && (!g->worn_ms || now - g->worn_ms > 45000)) {
        g->worn = true; g->worn_bpm = g->bpm;
        if (g->pair != w) { g->worn_ms = now; change_glasses(g, w, now_us + ((int64_t)((float)fast - frac(bt) + 1) * B), now_us, B * fast); }
    }
    if (g->swap_len && show >= g->swap_us) {
        const float x = (float)(show - g->swap_us) / (float)g->swap_len;
        if (x >= 1) { if (f.pair == g->pair) f.pair = g->next_pair; g->pair = g->next_pair; g->swap_len = 0; }
        else if (f.pair != PAIR_NONE) swap_glasses(&f, g->how, g->pair, g->next_pair, x);
    }
    if (now - g->blend_ms < g->blend_len) { const float t = ease((float)(now - g->blend_ms) / (float)g->blend_len); blend(&f, &g->from, &f, t); }
    /* his mouth moves when he talks, unless he's busy dancing */
    const bool talk = g->line && now - g->say_ms < g->say_len && g->level < g->floor_ * 3;       /* and he stops asking the moment he gets some */
    if (talk) { const float t = (float)(now - g->say_ms) / 1000; const float k = minf(1, t * 6); f.dy -= k * (4 + maxf(0, f.dy + f.pit - 1)); f.sq *= 1 - k; if (!g->locked && f.mouth == MO_LINE && t < (float)g->say_len / 1000 - 1.1f) f.o = 4 + (3.5f * sn(t * 4.3f)) + (1.5f * sn(t * 7.1f)); }
    g->shown = f;
    if (g->lights == 2) (void)memset(g->leds, 0, sizeof(g->leds));
    /* ---- what he feels: a live picture of the bass, for setting him down in a good spot ---- */
    if (g->feel_view) {
        char t[24]; uint8_t *fb = g->fb; float top = 4; for (int i = 0; i < PB_W; ++i) top = maxf(top, g->graph[i]);
        for (int i = 0; i < 122; ++i) { const int v = (int)((float)g->graph[(g->graph_i + PB_W - 122 + i) % PB_W] / top * 30); box(fb, 3 + i, 46 - v, 1, v + 1, true); }
        num(t, (int)(g->level * 10)); (void)strcat(t, ""); text(fb, 3, 3, "BASS", true); text(fb, 23, 3, t, true);
        text(fb, 45, 3, g->no_chip ? "MOTION CHIP OFF" : g->held ? "IN YOUR HANDS" : (g->locked ? "GOT IT" : (bass ? "LISTENING" : "NO BASS")), true);
        if (g->locked) { num(t, (int)(g->bpm + .5f)); (void)strcat(t, " BPM"); text(fb, 3, 51, t, true); text(fb, 50, 51, pb_style_name(g->style), true); if ((int)floorf(bt) % bar == 0 ? frac(bt) < .4f : frac(bt) < .15f) box(fb, 117, 51, 7, 5, true); }
        else if (g->last.score > 0) { num(t, (int)(g->last.bpm + .5f)); (void)strcat(t, "?"); text(fb, 3, 51, t, true); text(fb, 50, 51, pb_style_name(g->last.style), true); }
        num(t, (int)(g->last.score * 10)); text(fb, 3, 58, "SURE", true); text(fb, 23, 58, t, true);
        num(t, (int)(g->floor_ * 10)); text(fb, 43, 58, "QUIET", true); text(fb, 66, 58, t, true);
        num(t, g->fps); (void)strcat(t, " FPS"); text(fb, 125 - text_w(t), 58, t, true);
    } else pb_draw_face(g->fb, &f);
    const bool leave = g->leave_ms && now - g->leave_ms < 2500;
    if (leave || (g->toast[0] && now - g->toast_ms < 1900)) { const char *s = leave ? "PRESS B AGAIN TO LEAVE" : g->toast; const int w = text_w(s), x = (PB_W - w) / 2; box(g->fb, x - 3, 55, w + 6, 9, false); text(g->fb, x, 57, s, true); }
    else {
        g->leave_ms = 0;
        if (talk && !g->feel_view) {                          /* a speech bubble along the bottom */
            const int w2 = text_w(g->line), x = (PB_W - w2) / 2; uint8_t *fb = g->fb;
            box(fb, x - 5, 52, w2 + 10, 12, false); box(fb, x - 3, 54, w2 + 6, 9, true); box(fb, x - 4, 55, w2 + 8, 7, true); for (int i = 0; i < 3; ++i) box(fb, 64 - i, 51 + i, (2 * i) + 1, 1, true);
            text(fb, x, 56, g->line, false);
        }
    }
}
