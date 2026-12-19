/* POOM BOX: the part that doesn't touch any hardware. He feels bass through the motion chip, works out
   the beat, and dances to it. SPDX-License-Identifier: MIT. By Jay Chugstein. */
#ifndef POOMBOX_CORE_H
#define POOMBOX_CORE_H
#include <stdbool.h>
#include <stdint.h>

#define PB_W 128
#define PB_H 64
#define PB_LEDS 9
#define PB_RATE 416          /* motion chip readings a second */
#define PB_FRAMES 1024       /* about ten seconds of thumps */
#define PB_BINS 96           /* one bar, cut this fine */

enum { PB_A = 0, PB_B, PB_UP, PB_DOWN, PB_LEFT, PB_RIGHT };
enum { ST_BEAT = 0, ST_HOUSE, ST_ROCK, ST_HIPHOP, ST_LATIN, ST_DNB, ST_TRAP, ST_WALTZ, ST_COUNTRY, ST_COUNT };
enum { PAIR_CLASSIC = 0, PAIR_SHUTTER, PAIR_HEART, PAIR_VISOR, PAIR_COUNT, PAIR_NONE = PAIR_COUNT };

/* what his face is made of. All the floats can slide from one face to the next. */
typedef struct {
    float lx, ly, open, tilt, pup, eyey, brow, ba, bl, br, w, c, o, sk, teeth, tongue, mx, my, bub;
    float rot, dx, dy, zoom, yaw, pit, sq, s,   /* yaw and pit: his head turning and nodding. sq: squashed down */
        gx, gy, grot, split, gl, t, tear, blush, eq[6];
    uint8_t eye, mouth, pair, lens;
    int8_t wink;
} pb_face_t;

typedef struct { int16_t style; float bpm, score, fit; int32_t bar_us; int64_t t0_us; bool edge; } pb_guess_t;

typedef struct {
    uint8_t fb[PB_W * PB_H / 8];
    uint8_t leds[PB_LEDS][3];
    bool quit, save_dirty;

    /* ---- feeling ---- */
    float bq[3][2][2], k[2][5], lp1, lp2, grav[3], slow[3];
    float env[4];
    uint8_t env_i, dec; uint16_t boot;
    float rate; uint32_t rate_n; int64_t rate_us;       /* how fast the chip really runs: no two are the same */
    float onset[PB_FRAMES];
    uint16_t on_i, on_n;
    int64_t on_us;                       /* when the newest thump reading was felt */
    float level, floor_, usual;          /* bass now, with nothing playing, and usual for this song: in mg */
    uint8_t graph[PB_W]; uint8_t graph_i, graph_div; float graph_max;

    /* ---- working out the beat, a bit at a time ---- */
    uint8_t snap[PB_FRAMES]; uint16_t snap_n; int64_t snap_us; float snap_sd;
    uint16_t cand; bool thinking; pb_guess_t best[1], keep; pb_guess_t last, last_good;
    uint8_t agree, differ, weak; int8_t votes[ST_COUNT];
    bool locked; int16_t style; float bpm; int64_t t0_us; int64_t locked_us; float sure;
    uint32_t passes, on_total, think_at, loud_at; uint16_t quiet_n; bool quick; uint8_t fresh, doubt;

    /* ---- being held ---- */
    float lin[3], move_rms, gyro[3], gyro_rms, peak_hi, dir_hist, mv_lp, mv_amp, mv_prev, mv_prev2;
    uint8_t axis; float axis_e[6];
    bool held, face_down; int8_t up_sign; uint32_t held_ms, put_ms, still_ms, moved_ms, down_ms;
    uint32_t pk_ms[6]; uint8_t pk_n; bool dancing; float your_bpm, hype; uint32_t danced_ms;
    uint32_t dizzy_ms, tapped_ms, spin_ms, free_ms, shake_ms[6]; uint8_t shake_i;

    /* ---- the show ---- */
    uint32_t now, open_ms, press_ms, leave_ms, toast_ms, scene_ms; char toast[24];
    bool title, feel_view;
    uint8_t lights, pair, next_pair, how; int64_t swap_us; int32_t swap_len;
    uint8_t scene; int32_t phrase; uint8_t act, act_next, mid, last_acts[4], dance, dance_next, last_dances[3], pat; uint16_t phrases;
    uint8_t want; uint32_t want_ms; bool worn, half; float worn_bpm; uint32_t worn_ms;
    float on_avg; uint32_t kick_ms; uint16_t kicks;     /* each thump, the moment it's felt */
    const char *line; uint32_t say_ms; uint16_t say_len; uint8_t said;
    float hue, spread; uint8_t colours, last_pats[3]; uint16_t kick_seen; int turn_seen; uint32_t faint_ms;     /* the lights */
    bool hold, drop, stopped; uint32_t hold_ms, drop_ms, stop_ms; int32_t drop_beat;
    pb_face_t shown, from; uint32_t blend_ms; uint16_t blend_len;
    uint32_t rnd;
    uint8_t fps; bool fast_wire, no_chip;
} pb_t;

void pb_init(pb_t *g, uint32_t seed, uint32_t now_ms);
void pb_accel(pb_t *g, const int16_t raw[3], int64_t t_us);   /* one reading, 0.061 mg a step */
void pb_gyro(pb_t *g, const float dps[3]);                    /* about 30 times a second */
bool pb_think(pb_t *g, int work);                             /* a slice of working out the beat */
void pb_press(pb_t *g, uint8_t button, uint32_t now_ms);
void pb_tick(pb_t *g, int64_t now_us);
void pb_draw_face(uint8_t *fb, const pb_face_t *p);
const char *pb_style_name(int style);
#endif
