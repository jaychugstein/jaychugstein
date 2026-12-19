/* ---------------------------------------------------------------- feeling the bass and finding the beat */
/* how the lights flash for each style: its main thumps */
typedef struct { uint8_t beats, steps, n; uint8_t at[6]; float g[6]; } style_t;
static const style_t STY[ST_COUNT] = {
    [ST_BEAT] = { 4, 16, 4, {0, 4, 8, 12}, {1, 1, 1, 1} }, [ST_HOUSE] = { 4, 16, 4, {0, 4, 8, 12}, {1, 1, 1, 1} }, [ST_ROCK] = { 4, 16, 3, {0, 8, 10}, {1, 1, .8f} },
    [ST_HIPHOP] = { 4, 16, 3, {0, 7, 10}, {1, .7f, 1} }, [ST_LATIN] = { 4, 16, 6, {0, 3, 6, 8, 11, 14}, {1, .8f, .9f, 1, .8f, .9f} }, [ST_DNB] = { 4, 16, 2, {0, 10}, {1, 1} },
    [ST_TRAP] = { 4, 16, 3, {0, 6, 14}, {1, .6f, .8f} }, [ST_WALTZ] = { 3, 12, 3, {0, 4, 8}, {1, .35f, .35f} }, [ST_COUNTRY] = { 4, 16, 2, {0, 8}, {1, .9f} },
};
/* the rhythms he knows: where the thumps and bass notes fall in a bar (how hard, out of 9), and the speeds they're played at */
typedef struct { uint8_t style, beats, steps, lo, hi, w; const char *hits; } rhythm_t;      /* w: how much to trust it, in hundredths */
static const rhythm_t BOOK[] = {
    {ST_BEAT, 4, 4, 72, 180, 96, "9999"}, {ST_HOUSE, 4, 4, 114, 136, 100, "9999"}, {ST_HOUSE, 4, 8, 108, 142, 100, "94949494"},
    {ST_ROCK, 4, 16, 100, 134, 103, "9000000090700000"}, {ST_ROCK, 4, 8, 94, 134, 103, "93379333"}, {ST_ROCK, 4, 8, 152, 180, 103, "93379333"}, {ST_ROCK, 4, 8, 84, 134, 100, "93339333"}, {ST_ROCK, 4, 8, 134, 170, 94, "93339333"}, {ST_ROCK, 4, 8, 100, 134, 100, "90309730"},
    {ST_COUNTRY, 4, 4, 80, 133, 98, "9090"}, {ST_COUNTRY, 4, 4, 133, 156, 84, "9090"}, {ST_COUNTRY, 4, 8, 80, 130, 96, "90309037"}, {ST_BEAT, 4, 4, 60, 80, 96, "9090"},
    {ST_HIPHOP, 4, 16, 74, 106, 100, "9000000700900000"}, {ST_HIPHOP, 4, 16, 62, 104, 100, "9000000400900000"}, {ST_HIPHOP, 4, 16, 62, 104, 100, "9003004090040000"}, {ST_HIPHOP, 4, 16, 92, 118, 100, "9054000500900400"},
    {ST_LATIN, 4, 16, 86, 112, 100, "9007008090070080"}, {ST_LATIN, 4, 16, 84, 110, 100, "9005905090059050"}, {ST_LATIN, 4, 16, 88, 134, 103, "9009000090090000"}, {ST_LATIN, 4, 16, 84, 112, 100, "3009009000090090"},
    {ST_LATIN, 4, 16, 86, 110, 98, "9000007000009000"}, {ST_LATIN, 4, 16, 90, 140, 98, "8007900780079007"},
    {ST_DNB, 4, 16, 156, 180, 104, "9000000000900000"}, {ST_DNB, 4, 16, 156, 180, 97, "9080000500980000"},
    {ST_TRAP, 4, 16, 134, 152, 104, "9000005000000070"}, {ST_TRAP, 4, 16, 134, 150, 100, "9008004000040050"}, {ST_TRAP, 4, 16, 130, 148, 98, "9020303030503030"}, {ST_HOUSE, 4, 16, 124, 138, 98, "9003003000900030"},
    {ST_HOUSE, 4, 16, 106, 120, 98, "5009509050950900"}, {ST_BEAT, 4, 12, 84, 140, 98, "904404904404"}, {ST_BEAT, 4, 24, 60, 80, 98, "900040400040900040400040"}, {ST_BEAT, 4, 16, 62, 92, 98, "5004004090400400"},
    {ST_ROCK, 4, 8, 94, 136, 94, "93379337"}, {ST_ROCK, 4, 16, 74, 112, 100, "9080203090290020"}, {ST_ROCK, 4, 16, 96, 128, 98, "9080003090300030"}, {ST_ROCK, 4, 16, 92, 132, 98, "9007007090403000"},
    {ST_HIPHOP, 4, 16, 74, 100, 100, "9007000050900000"}, {ST_HIPHOP, 4, 16, 74, 104, 98, "9070000900070000"}, {ST_HIPHOP, 4, 16, 74, 104, 100, "9000080090000300"}, {ST_LATIN, 4, 16, 92, 116, 98, "9003007090500070"},
    {ST_LATIN, 4, 16, 94, 136, 98, "9000000090090000"}, {ST_HOUSE, 4, 16, 100, 130, 98, "9000900590009000"}, {ST_BEAT, 4, 16, 64, 92, 98, "0040404090005000"},
    {ST_WALTZ, 3, 3, 84, 176, 100, "933"},
};
#define BOOK_N ((int)(sizeof(BOOK) / sizeof(BOOK[0])))
const char *pb_style_name(int s) { static const char *const n[ST_COUNT] = {"THE BEAT", "HOUSE", "ROCK", "HIP-HOP", "LATIN", "DRUM AND BASS", "TRAP", "WALTZ", "COUNTRY"}; return (s >= 0 && s < ST_COUNT) ? n[s] : "?"; }
#define HISS 2.0f                /* the chip's own noise. Much over this at the start is already music */
#define FEEL .15f
#define BPM_LO 60
#define BPM_STEPS 241            /* half steps up to 180 */
#define LATE_US 62000            /* the filters make every thump look this much later than it was */

static void biquad(float *k, float f, bool high)
{
    const float w = 6.2831853f * f / PB_RATE, c = cosf(w), a = sinf(w) / 1.41421356f, a0 = 1 + a, b = high ? (1 + c) : (1 - c);
    k[0] = b * .5f / a0; k[1] = (high ? -b : b) / a0; k[2] = k[0]; k[3] = -2 * c / a0; k[4] = (1 - a) / a0;
}
static float bq(const float *k, float *z, float x) { const float y = (k[0] * x) + z[0]; z[0] = (k[1] * x) - (k[3] * y) + z[1]; z[1] = (k[2] * x) - (k[4] * y); return y; }

void pb_accel(pb_t *g, const int16_t raw[3], int64_t t_us)
{
    float e = 0, j = 0;
    if (!g->rate_n) g->rate_us = t_us;
    if (++g->rate_n > 4096) { const float r = 4096e6f / (float)(t_us - g->rate_us); if (r > 370 && r < 460) g->rate += (r - g->rate) * (absf(r - g->rate) > 4 ? 1 : .4f); g->rate_n = 0; }
    for (int i = 0; i < 3; ++i) {
        const float mg = (float)raw[i] * 0.061f;
        if (g->grav[0] == 0 && g->grav[1] == 0 && g->grav[2] == 0) { g->slow[i] = mg; if (i == 2) { g->grav[0] = g->slow[0]; g->grav[1] = g->slow[1]; g->grav[2] = g->slow[2] + 0.01f; } }
        const float y = bq(g->k[1], g->bq[i][1], bq(g->k[0], g->bq[i][0], mg - g->grav[i]));
        e += absf(y);
        g->slow[i] += (mg - g->slow[i]) * 0.10f;                 /* up to about 7 Hz: hands, not music */
        g->grav[i] += (mg - g->grav[i]) * 0.004f;
        j = maxf(j, absf(mg - g->slow[i]));
    }
    g->peak_hi = maxf(g->peak_hi, j);
    g->lp1 += (e - g->lp1) * 0.17f; g->lp2 += (g->lp1 - g->lp2) * 0.17f;
    if (++g->dec < 4) return;
    g->dec = 0;
    const float env = g->lp2, d = env - g->env[g->env_i];        /* against 4 frames, 38 ms, ago */
    g->env[g->env_i] = env; g->env_i = (uint8_t)((g->env_i + 1) & 3);
    g->onset[g->on_i] = d > 0 ? d : 0; g->on_i = (uint16_t)((g->on_i + 1) % PB_FRAMES); if (g->on_n < PB_FRAMES) g->on_n++;
    g->on_us = t_us; g->on_total++;
    if (d > (g->on_avg * 3) + (g->floor_ * .12f) && d > 0 && (uint32_t)(t_us / 1000) - g->kick_ms > 190) { g->kick_ms = (uint32_t)(t_us / 1000); g->kicks++; }
    g->on_avg += ((d > 0 ? d : 0) - g->on_avg) * .008f;
    g->level += (env - g->level) * (env > g->level ? 0.10f : 0.028f);
    /* how it feels with nothing playing: quick to go down, and very slow to go up while there's no beat */
    if (g->boot < 110) { g->floor_ = ++g->boot < 40 ? env : g->floor_ + ((env - g->floor_) * 0.05f); g->floor_ = minf(g->floor_, HISS); }
    else if (g->level < g->floor_) g->floor_ += (g->level - g->floor_) * 0.05f; else if (!g->locked && !g->held) g->floor_ += g->floor_ * 0.00004f;
    /* when the music started: the quiet before it mustn't count as part of the song */
    if (g->level > (g->floor_ * 1.4f) + .1f) g->quiet_n = 0; else if (++g->quiet_n > 150) g->loud_at = g->on_total;
    g->graph_max = maxf(g->graph_max, env);
    if (++g->graph_div >= 4) { g->graph_div = 0; g->graph[g->graph_i] = (uint8_t)clampf(g->graph_max * 8, 0, 255); g->graph_i = (uint8_t)((g->graph_i + 1) % PB_W); g->graph_max = 0; }
}
static const int16_t KER[4] = { 256, 181, 64, 11 };
static int32_t s_mul[sizeof(BOOK) / sizeof(BOOK[0])];       /* evens them out, so a busy rhythm doesn't beat a simple one */
static uint8_t s_at[sizeof(BOOK) / sizeof(BOOK[0])][13], s_g[sizeof(BOOK) / sizeof(BOOK[0])][12];      /* where each hit falls, ending in 255 */
static void beat_init(pb_t *g)
{
    biquad(g->k[0], 36, true); biquad(g->k[1], 105, false); g->quiet_n = 200; g->floor_ = 0.5f; g->rate = PB_RATE;
    for (int s = 0; s < BOOK_N; ++s) {
        float t[PB_BINS] = {0}, m = 0, v = 0; int n = 0;
        for (int i = 0; i < BOOK[s].steps; ++i) if (BOOK[s].hits[i] > '0' && n < 12) {
            const int at = i * PB_BINS / BOOK[s].steps; s_at[s][n] = (uint8_t)at; s_g[s][n++] = (uint8_t)((BOOK[s].hits[i] - '0') * 16 / 9);
            for (int j = -3; j <= 3; ++j) t[(at + j + PB_BINS) % PB_BINS] += (float)(s_g[s][n - 1] * KER[j < 0 ? -j : j]) / 4096;
        }
        s_at[s][n] = 255;
        for (int i = 0; i < PB_BINS; ++i) m += t[i] / PB_BINS;
        for (int i = 0; i < PB_BINS; ++i) v += (t[i] - m) * (t[i] - m);
        s_mul[s] = (int32_t)(4096.0f * (float)BOOK[s].w * .01f / sqrtf(v));
    }
}
static float near_(float a, float b) { return absf((a / b) - 1); }
static int32_t beat_us(const pb_t *g) { return (int32_t)(60e6f / g->bpm); }
static float s_fit[2][BPM_STEPS];               /* how well each speed did: for anything, and for the beat he's on */
/* fold ten seconds of thumps into one bar at this speed, and see which rhythm it looks like */
static void try_speed(pb_t *g, int beats, int step)
{
    const float bpm = BPM_LO + (0.5f * (float)step);
    const uint32_t inc = (uint32_t)(4294967296.0f * bpm / (60.0f * (float)beats) / (g->rate / 4.0f));
    static int32_t h[PB_BINS], w[PB_BINS]; static uint16_t c[PB_BINS];
    (void)memset(h, 0, sizeof(h)); (void)memset(c, 0, sizeof(c));
    uint32_t ph = 0;
    for (int i = 0; i < g->snap_n; ++i, ph += inc) { const uint32_t b = ((ph >> 16) * PB_BINS) >> 16; h[b] += g->snap[i]; c[b]++; }
    int32_t mean = 0;
    for (int i = 0; i < PB_BINS; ++i) { h[i] = c[i] ? (h[i] * 16) / c[i] : 0; mean += h[i]; }
    mean /= PB_BINS;
    float nr = 0;
    for (int i = 0; i < PB_BINS; ++i) { h[i] -= mean; nr += (float)(h[i] * h[i]); }
    nr = sqrtf(nr) + 1e-3f;
    for (int i = 0; i < PB_BINS; ++i) {
        int32_t v = h[i] * KER[0];
        for (int j = 1; j < 4; ++j) v += (h[(i + j) % PB_BINS] + h[(i + PB_BINS - j) % PB_BINS]) * KER[j];
        w[i] = v >> 4;
    }
    /* if he's already dancing at about this speed, how well does the beat he's on explain it? */
    int here = -1; const int beat = PB_BINS / beats;
    const float start = (float)(g->snap_n - 1) * 4e6f / g->rate, bar_us = 60e6f * (float)beats / bpm;
    if (g->locked && near_(bpm, g->bpm) < .03f) {
        /* lined up in the middle of what was felt, so a hair of speed doesn't matter */
        const double mid = (double)(g->snap_us - g->t0_us) - (start * .5f) - LATE_US; const float ph_ = (float)(mid / beat_us(g) - floor(mid / beat_us(g)));       /* where in his beat that moment is */
        const float at = (start * .5f / bar_us * PB_BINS) - (ph_ * (float)beat); here = (int)fmd(at, (float)beat);
    }
    /* whatever the rhythm, big thumps mostly land on the beat: hardest on the one, then the three. This says how much each
       starting point agrees with that, so when a rhythm could be read two ways, he picks the likelier one */
    static int32_t feel[PB_BINS];
    for (int r = 0; r < PB_BINS; ++r) {
        feel[r] = 0; if (beats == 3) continue;
        static const int8_t M[16] = {9, -3, -1, -2, 4, -3, -1, -2, 7, -3, -1, -2, 4, -3, -1, -2}; int32_t v = 0;
        for (int i = 0, q = r; i < 16; ++i) { v += (w[q] >> 4) * M[i]; q += 6; if (q >= PB_BINS) q -= PB_BINS; }
        feel[r] = v * (int32_t)(FEEL * 11.4f * 16) / 16;
    }
    for (int s = 0; s < BOOK_N; ++s) {
        const rhythm_t *t = &BOOK[s];
        if (t->beats != beats || bpm < t->lo || bpm > t->hi) continue;
        int32_t top = INT32_MIN, top2 = INT32_MIN; int at = 0, at2 = 0;
#define AT(R) ({ int32_t v_ = 0; for (const uint8_t *p = s_at[s], *q = s_g[s]; *p != 255; ++p, ++q) { int i = (R) + *p; if (i >= PB_BINS) i -= PB_BINS; v_ += (w[i] >> 4) * *q; } (int32_t)(((int64_t)v_ * s_mul[s]) >> 8) + feel[R]; })
        for (int r = 0; r < PB_BINS; r += 2) {
            const int32_t v = AT(r);
            if (v > top) { top = v; at = r; }
            if (here >= 0 && v > top2) { int d = (r - here) % beat; if (d < 0) d += beat; if (d <= 2 || d >= beat - 2) { top2 = v; at2 = r; } }
        }
        for (int k = 0; k < 2; ++k) {                     /* and the places either side, to be exact */
            int32_t *const tp = k ? &top2 : &top; int *const ap = k ? &at2 : &at; const int c = *ap;
            if (*tp != INT32_MIN) for (int j = -1; j <= 1; j += 2) { const int r = (c + j + PB_BINS) % PB_BINS; const int32_t v = AT(r); if (v > *tp) { *tp = v; *ap = r; } }
        }
        for (int k = 0; k < 2; ++k) {
            if (k) { if (top2 == INT32_MIN) break; top = top2; at = at2; }
            const float dotp = (float)top / (beats == 4 ? 256 * (1 + (FEEL * .75f)) : 256), fit = dotp / nr; float score = dotp / (g->snap_sd * 16);
            if (beats == 3) {                             /* only a waltz if one thump in three is clearly the big one, and the other two are really there */
                const int32_t a = w[at], q = w[(at + 32) % PB_BINS], z = w[(at + 64) % PB_BINS], m = w[(at + 48) % PB_BINS], lo = w[(at + 16) % PB_BINS] < w[(at + 80) % PB_BINS] ? w[(at + 16) % PB_BINS] : w[(at + 80) % PB_BINS];
                if ((q + z) * 10 > a * 13 || m * 2 > q + z || (q < z ? q : z) < lo + (a / 24)) score *= .5f;
            }
            int off = 0; if (k) { off = (at - here) % beat; if (off < 0) off += beat; if (off > beat / 2) off -= beat; }      /* right at the edge means it isn't a thump, just the side of another one */
            if (beats == 4 && score * fit > s_fit[k][step]) s_fit[k][step] = score * fit;
            pb_guess_t *b = k ? &g->keep : &g->best[0];
            if (score * fit > b->score * b->fit) {
                b->style = t->style; b->bpm = bpm; b->score = score; b->fit = fit; b->bar_us = (int32_t)bar_us;
                b->edge = off > 2 || off < -2; b->t0_us = g->snap_us - (int64_t)start + (int64_t)(bar_us * ((float)at + 0.5f) / PB_BINS) - LATE_US;
                b->t0_us += (int64_t)((float)(int)(start * .5f / bar_us) * bar_us);
            }
        }
    }
}
static void got_pass(pb_t *g);
#define QUICK_M 1.4f
#define EARLY_M 1.12f
#define LATE_M 1.3f
#define FAINT .6f
#define PATIENCE 10
#define QUICK_F .6f
#define DOUBTS 5
#define FIRST_N 170
#define SHORT_N 470
bool pb_think(pb_t *g, int work)
{
    if (!g->thinking) {
        /* the first look is after two and a half seconds, then again and again as more thumps come in.
           Once he's got a song, every other look is at the last few seconds only, to catch the next one */
        const uint32_t heard = g->on_total - g->loud_at + 12; int have = heard < g->on_n ? (int)heard : g->on_n;
        if (g->quiet_n > 150 && g->on_n > 800) have = g->on_n;        /* nothing loud, but maybe a quiet beat that was there all along */
        if (have < FIRST_N || (uint32_t)(g->on_total - g->think_at) < (g->locked ? 44U : 16U)) return false;
        g->think_at = g->on_total; g->quick = g->locked && have > SHORT_N + 150 && g->passes % 3;
        /* squash the loudest few, so one bump on the table doesn't count for everything */
        float top = 0, sum = 0; uint16_t hist[32] = {0}; const int n = g->quick ? SHORT_N : have, st = (g->on_i + PB_FRAMES - n) % PB_FRAMES;
        for (int i = 0; i < n; ++i) { top = maxf(top, g->onset[(st + i) % PB_FRAMES]); sum += g->onset[(st + i) % PB_FRAMES]; }
        if (top < 1e-4f) return false;
        /* the middle of the crowd, not the odd giant: look again if one spike stretches the scale */
        float clip = minf(top, (sum / (float)n) * 12);
        for (int i = 0; i < n; ++i) { int b = (int)(g->onset[(st + i) % PB_FRAMES] / clip * 31); hist[b > 31 ? 31 : b]++; }
        int left = n / 100, b = 31; while (b > 2 && left > hist[b]) left -= hist[b--];
        clip *= (float)(b + 1) / 32;
        float m = 0, v = 0;
        for (int i = 0; i < n; ++i) { const float u = minf(1, g->onset[(st + i) % PB_FRAMES] / clip) * 255; g->snap[i] = (uint8_t)u; m += u; v += u * u; }
        m /= (float)n; g->snap_sd = sqrtf(maxf(1, (v / (float)n) - (m * m))); g->snap_n = (uint16_t)n; g->snap_us = g->on_us;
        (void)memset(g->best, 0, sizeof(g->best)); (void)memset(&g->keep, 0, sizeof(g->keep)); (void)memset(s_fit, 0, sizeof(s_fit)); g->cand = 0; g->thinking = true;
    }
    while (work-- > 0) {
        if (g->cand < BPM_STEPS) try_speed(g, 4, g->cand); else try_speed(g, 3, 48 + g->cand - BPM_STEPS);
        if (g->snap_n < 640) g->cand++;                  /* a short listen can't tell half steps apart */
        if (g->snap_n < 640 && g->cand >= BPM_STEPS - 1) g->cand = BPM_STEPS + 185;      /* or a waltz from anything else */
        if (++g->cand >= BPM_STEPS + 185) { g->thinking = false; got_pass(g); return true; }
    }
    return false;
}
/* how much a guess has to stand out (score times fit): a lot after a couple of seconds, less as the song goes on */
static float need_(int n) { return n < 200 ? 6.6f : (n < 600 ? 6.6f - ((float)(n - 200) * .0070f) : (n < 1024 ? 3.8f - ((float)(n - 600) * .0024f) : 2.8f)); }
static void lock_to(pb_t *g, const pb_guess_t *b, int64_t now)
{
    g->style = b->style; g->bpm = b->bpm; g->t0_us = b->t0_us; g->sure = b->score;
    if (!g->locked) { g->locked = true; g->locked_us = now; g->want = PAIR_NONE; if (near_(g->worn_bpm, g->bpm) > .03f) g->worn = false;         /* a new song, so he may change */
        g->phrase = -1; g->phrases = 0; }
}
/* the true speed is usually between two he tried, so weigh up the ones around the winner */
static float fine(int k, const pb_guess_t *b)
{
    const int c = (int)(((b->bpm - BPM_LO) * 2) + .5f); if (b->style == ST_WALTZ || c < 4 || c >= BPM_STEPS - 4) return b->bpm;
    float top = 0, sum = 0, at = 0;
    for (int i = c - 4; i <= c + 4; ++i) top = maxf(top, s_fit[k][i]);
    for (int i = c - 4; i <= c + 4; ++i) { const float q = s_fit[k][i] - (top * .8f); if (q > 0) { sum += q; at += q * (float)(i - c); } }
    return sum > 0 ? b->bpm + (.5f * at / sum) : b->bpm;
}
static void got_pass(pb_t *g)
{
    g->best[0].bpm = fine(0, &g->best[0]); g->keep.bpm = fine(1, &g->keep); pb_guess_t w = g->best[0]; const float q = w.score * w.fit, kq = g->keep.score * g->keep.fit; g->passes++;
    if (!g->quick) g->last = w;
    if (g->held) return;                                  /* hands shake more than speakers do */
    /* either it stands out right away, or it's fainter but keeps coming out the same */
    const float need = need_(g->snap_n); const bool good = q > need && w.fit > 0.42f, maybe = q > need * FAINT && w.fit > 0.42f;
    const bool again = near_(w.bpm, g->last_good.bpm) < .02f || near_(w.bpm * 2, g->last_good.bpm) < .02f || near_(w.bpm, g->last_good.bpm * 2) < .02f;
    if (!g->locked) {
        if (!maybe) { if (g->agree) g->agree--; return; }
        if (g->agree && again) g->agree = (uint8_t)(g->agree + (good ? 4 : 1)); else g->agree = good ? 4 : 1;
        g->last_good = w;
        if (g->agree >= PATIENCE) {
            g->agree = 0; g->floor_ = minf(g->floor_, g->level * .6f);         /* this is music, so quiet must be well under it */
            lock_to(g, &w, g->on_us); (void)memset(g->votes, 0, sizeof(g->votes));
        }
        return;
    }
    if (g->level < g->floor_ * 1.2f) return;              /* the music's gone quiet: nothing new to learn */
    /* he sticks with the beat he's on unless something else explains what he feels a good deal better, a few times running */
    const bool early = g->on_us - g->locked_us < 9000000LL, beaten = q > need * (kq < q * .45f ? QUICK_F : 1) && w.fit > .42f && q > kq * (g->quick ? QUICK_M : (early ? EARLY_M : LATE_M));
    uint8_t *const c = g->quick ? &g->fresh : &g->differ;
    /* when he's right, his own beat explains nearly everything he feels. When it's left over from the last song, it's more
       like a third. So if it keeps looking bad, he lets go, and goes back to nodding at each thump until he's got the new one */
    const float r = kq / q; int more = r < .28f ? 2 : (r < .45f ? 1 : (r < .6f ? 0 : -3));
    /* the best guess being his own speed, or half or double it, is a good sign however it looks. Three against two is easily confused, so that says nothing */
    if (near_(w.bpm, g->bpm) < .02f || near_(w.bpm * 2, g->bpm) < .02f || near_(w.bpm, g->bpm * 2) < .02f) more = -3;
    else if (more > 0 && (near_(w.bpm * 1.5f, g->bpm) < .02f || near_(w.bpm, g->bpm * 1.5f) < .02f || near_(w.bpm * .75f, g->bpm) < .02f || near_(w.bpm, g->bpm * .75f) < .02f)) more = 0;
    const int doubt = g->doubt + more; g->doubt = (uint8_t)(doubt < 0 ? 0 : doubt);
    if (g->doubt >= DOUBTS) { g->doubt = g->agree = g->fresh = g->differ = 0; g->locked = false; g->on_n = g->on_n < SHORT_N ? g->on_n : SHORT_N; return; }
    if (beaten) {
        if (*c && again) ++*c; else *c = 1;
        g->last_good = w;
        if (*c >= 3) {
            *c = 0; g->doubt = 0; const bool new_song = near_(w.bpm, g->bpm) > .04f; if (g->quick && new_song) g->on_n = SHORT_N;
            if (new_song) g->locked = false;
            lock_to(g, &w, g->on_us); (void)memset(g->votes, 0, sizeof(g->votes));
        }
        return;
    }
    if (*c) --*c;
    if (g->quick) return;
    if (kq < need_(g->snap_n) * .8f) return;
    w = g->keep; g->sure = w.score;
    for (int s = 0; s < ST_COUNT; ++s) g->votes[s] = (int8_t)(s == w.style ? (g->votes[s] < 6 ? g->votes[s] + 1 : 6) : (g->votes[s] > 0 ? g->votes[s] - 1 : 0));
    if (w.style != g->style && g->votes[w.style] >= 4) { g->style = w.style; g->t0_us += (int64_t)llround((double)(w.t0_us - g->t0_us) / beat_us(g)) * beat_us(g); }      /* same beat, but it may start the bar somewhere else */
    /* ease towards what he just felt, so he never jumps mid-move */
    const int32_t B = beat_us(g); const int32_t err = (int32_t)((w.t0_us - g->t0_us) - ((int64_t)llround((double)(w.t0_us - g->t0_us) / B) * B));
    const float nb = g->bpm + ((w.bpm - g->bpm) * .3f);
    /* keep this beat where it is while the speed changes a hair */
    const int64_t k = (g->on_us - g->t0_us) / B, at = g->t0_us + (k * B); g->bpm = nb; g->t0_us = at - (k * beat_us(g)) + (w.edge ? 0 : err * 2 / 5);
}
