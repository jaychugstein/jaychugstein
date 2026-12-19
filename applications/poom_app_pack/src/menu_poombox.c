// POOM BOX, by Jay Chugstein
// SPDX-License-Identifier: MIT
//
// The hardware side: the motion chip, the screen, the lights, the buttons and the save. Everything he
// thinks and draws is in poombox_core.c, which can also be tested on a computer.
//
// The motion chip stores up 416 readings a second by itself, and they're collected each frame, so no
// thump is missed while the screen is being drawn. The screen and the chip share one wire, which the
// firmware runs at 100 kHz. Both are made for 400, so while he's open they get their own 400 kHz
// connection. If that doesn't answer cleanly, it carries on at the firmware's speed.
//
// He never makes a sound: the POOM's buzzer would shake the chip, and he'd dance to himself.

#include "menu_poombox.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "Arduboy2.h"
#include "bsp_pong.h"
#include "button_driver.h"
#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c.h"
#include "input_events.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "poom_imu_stream.h"
#include "poom_led_rainbow.h"
#include "poom_sbus.h"
#include "poombox_core.h"
#include "ws2812.h"

#define PBX_TAG "poombox"
#define PBX_STACK (8192U)
#define PBX_PRIO (4U)
#define PBX_FRAME_US (33333LL)
#define PBX_MENU_RESUME "poom/menu/resume"
#define PBX_NVS "poombox"
#define PBX_LED_MOST (3800U)         /* all the light values added up: about 300 mA. Full white on all nine would be 540 */
#define PBX_WIRE_HZ (400000U)
#define PBX_WIRE_MS (20)

#define IMU_ADDR (0x6BU)
#define IMU_WHO_AM_I (0x0FU)
#define IMU_ID (0x6AU)
#define IMU_FIFO_STATUS1 (0x3AU)
#define IMU_FIFO_DATA (0x3EU)
#define IMU_GYRO (0x22U)
#define IMU_BURST (30)               /* readings in one go: 180 bytes */

#define SCREEN_ADDR (0x3CU)
#define SCREEN_FIRST_COLUMN (2U)     /* this screen's memory is a little wider than its glass */

static TaskHandle_t s_task;
static volatile bool s_active;
static bool s_subscribed;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t s_press[16];
static volatile uint8_t s_head, s_tail;
static pb_t *s_g;
static uint8_t *s_shown;             /* what's on the screen now */
static bool s_shown_ok;
static i2c_master_dev_handle_t s_imu, s_screen;
static ws2812_strip_t s_strip;
static bool s_strip_ok, s_rainbow_was;
static uint8_t s_led_last[PB_LEDS][3];

/* ------------------------------------------------------------------ the wire */

static bool imu_read_(uint8_t reg, uint8_t *to, uint16_t len)
{
    bool ok;
    i2c_lock();
    if (s_imu != NULL)
    {
        ok = (i2c_master_transmit_receive(s_imu, &reg, 1U, to, len, PBX_WIRE_MS) == ESP_OK);
    }
    else
    {
        i2c_start();
        ok = (i2c_tx_dev(IMU_ADDR, &reg, 1U, false, true) == 0U) && (i2c_rx_dev(IMU_ADDR, to, len) == 0U);
    }
    i2c_unlock();
    return ok;
}

static bool imu_write_(uint8_t reg, uint8_t value)
{
    uint8_t b[2] = {reg, value};
    bool ok;
    i2c_lock();
    if (s_imu != NULL)
    {
        ok = (i2c_master_transmit(s_imu, b, sizeof(b), PBX_WIRE_MS) == ESP_OK);
    }
    else
    {
        i2c_start();
        ok = (i2c_tx_dev(IMU_ADDR, b, sizeof(b), true, true) == 0U);
    }
    i2c_unlock();
    return ok;
}

static void wire_slow_(void)
{
    i2c_lock();
    if (s_imu != NULL)
    {
        (void)i2c_master_bus_rm_device(s_imu);
        s_imu = NULL;
    }
    if (s_screen != NULL)
    {
        (void)i2c_master_bus_rm_device(s_screen);
        s_screen = NULL;
    }
    i2c_unlock();
}

/* opens the fast connection, and only keeps it if the chip answers right every time */
static bool wire_fast_(void)
{
    i2c_master_bus_handle_t bus = NULL;
    if ((i2c_master_get_bus_handle(I2C_PORT_NUM, &bus) != ESP_OK) || (bus == NULL))
    {
        return false;
    }
    i2c_device_config_t cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = IMU_ADDR, .scl_speed_hz = PBX_WIRE_HZ};
    i2c_lock();
    bool ok = (i2c_master_bus_add_device(bus, &cfg, &s_imu) == ESP_OK);
    cfg.device_address = SCREEN_ADDR;
    ok = ok && (i2c_master_bus_add_device(bus, &cfg, &s_screen) == ESP_OK);
    i2c_unlock();
    for (int i = 0; ok && (i < 60); ++i)
    {
        uint8_t id = 0U;
        ok = imu_read_(IMU_WHO_AM_I, &id, 1U) && (id == IMU_ID);
    }
    static const uint8_t nop[2] = {0x00U, 0xE3U};
    for (int i = 0; ok && (i < 20); ++i)
    {
        i2c_lock();
        ok = (i2c_master_transmit(s_screen, nop, sizeof(nop), PBX_WIRE_MS) == ESP_OK);
        i2c_unlock();
    }
    if (!ok)
    {
        wire_slow_();
    }
    return ok;
}

/* ------------------------------------------------------------------ the motion chip */

static bool imu_start_(void)
{
    return imu_write_(0x0AU, 0x00U) &&      /* empty the store */
           imu_write_(0x12U, 0x44U) &&      /* whole readings only, and let long reads run on */
           imu_write_(0x10U, 0x60U) &&      /* movement: 416 a second, 2 g, nothing smoothed away below 200 Hz */
           imu_write_(0x17U, 0x00U) &&
           imu_write_(0x11U, 0x4CU) &&      /* turning: 104 a second, up to 2000 degrees a second */
           imu_write_(0x16U, 0x00U) &&
           imu_write_(0x08U, 0x01U) &&      /* store every movement reading, and no turning */
           imu_write_(0x0AU, 0x36U);        /* keep storing at 416, dropping the oldest if it fills */
}

/* collects everything stored since last time. False if the chip didn't answer. */
static bool imu_collect_(pb_t *g)
{
    static int16_t r[IMU_BURST][3];
    uint8_t st[4];
    if (!imu_read_(IMU_FIFO_STATUS1, st, sizeof(st)))
    {
        return false;
    }
    const int64_t now = esp_timer_get_time();
    int words = st[0] | ((st[1] & 0x07) << 8);
    const int part = (st[2] | ((st[3] & 0x03) << 8)) % 3;
    if ((part != 0) && (words >= 3))
    {
        uint8_t skip[4];                     /* start on a whole reading */
        if (!imu_read_(IMU_FIFO_DATA, skip, (uint16_t)((3 - part) * 2)))
        {
            return false;
        }
        words -= (3 - part);
    }
    int left = words / 3;
    const float step = 1e6f / g->rate;
    while (left > 0)
    {
        const int n = (left > IMU_BURST) ? IMU_BURST : left;
        if (!imu_read_(IMU_FIFO_DATA, (uint8_t *)r, (uint16_t)(n * 6)))
        {
            return false;
        }
        left -= n;
        for (int i = 0; i < n; ++i)
        {
            pb_accel(g, r[i], now - (int64_t)((float)(left + n - 1 - i) * step));
        }
    }
    int16_t t[3];
    if (imu_read_(IMU_GYRO, (uint8_t *)t, sizeof(t)))
    {
        const float dps[3] = {(float)t[0] * 0.07f, (float)t[1] * 0.07f, (float)t[2] * 0.07f};
        pb_gyro(g, dps);
    }
    return true;
}

/* ------------------------------------------------------------------ the screen */

static bool screen_send_(int page, int x, const uint8_t *from, int n)
{
    static uint8_t b[PB_W + 1];
    const uint8_t col = (uint8_t)(x + SCREEN_FIRST_COLUMN);
    const uint8_t at[4] = {0x00U, (uint8_t)(col & 0x0FU), (uint8_t)(0x10U | (col >> 4)), (uint8_t)(0xB0U | page)};
    b[0] = 0x40U;
    (void)memcpy(&b[1], from, (size_t)n);
    i2c_lock();
    const bool ok = (i2c_master_transmit(s_screen, at, sizeof(at), PBX_WIRE_MS) == ESP_OK) &&
                    (i2c_master_transmit(s_screen, b, (size_t)n + 1U, PBX_WIRE_MS) == ESP_OK);
    i2c_unlock();
    return ok;
}

/* sends only what changed */
static void screen_push_(const uint8_t *fb)
{
    if (s_screen == NULL)
    {
        (void)memcpy(poom_arduboy_get_buffer(), fb, PB_W * PB_H / 8);
        poom_arduboy_display();
        return;
    }
    for (int page = 0; page < (PB_H / 8); ++page)
    {
        const uint8_t *now = &fb[page * PB_W];
        uint8_t *was = &s_shown[page * PB_W];
        int x = 0;
        while (x < PB_W)
        {
            while (s_shown_ok && (x < PB_W) && (now[x] == was[x]))
            {
                ++x;
            }
            if (x >= PB_W)
            {
                break;
            }
            const int start = x;
            int last = x;
            for (; (x < PB_W) && ((x - last) < 8); ++x)
            {
                if (!s_shown_ok || (now[x] != was[x]))
                {
                    last = x;
                }
            }
            if (!screen_send_(page, start, &now[start], last - start + 1))
            {
                s_shown_ok = false;          /* send it all again next time */
                return;
            }
            (void)memcpy(&was[start], &now[start], (size_t)(last - start + 1));
        }
    }
    s_shown_ok = true;
}

/* ------------------------------------------------------------------ lights */

static void leds_begin_(void)
{
    s_rainbow_was = poom_led_rainbow_deinit();
    s_strip_ok = (ws2812_init(&s_strip, PIN_NUM_WS2812, PIN_NUM_LEDS, false, (10 * 1000 * 1000)) == ESP_OK);
    if (s_strip_ok)
    {
        ws2812_set_brightness(&s_strip, 255U);
        ws2812_clear(&s_strip);
        (void)ws2812_show(&s_strip);
    }
    (void)memset(s_led_last, 0, sizeof(s_led_last));
}

static void leds_push_(const pb_t *g)
{
    if (!s_strip_ok || (memcmp(s_led_last, g->leds, sizeof(s_led_last)) == 0))
    {
        return;
    }
    (void)memcpy(s_led_last, g->leds, sizeof(s_led_last));
    /* as bright as they go, unless so many are lit at once that it would ask too much of the battery */
    uint32_t sum = 0U;
    for (int i = 0; i < PB_LEDS; ++i)
    {
        sum += (uint32_t)g->leds[i][0] + g->leds[i][1] + g->leds[i][2];
    }
    const uint32_t k = (sum > PBX_LED_MOST) ? ((PBX_LED_MOST * 256U) / sum) : 256U;
    for (int i = 0; (i < PB_LEDS) && (i < PIN_NUM_LEDS); ++i)
    {
        ws2812_set_pixel(&s_strip, i, (uint8_t)((g->leds[i][0] * k) >> 8), (uint8_t)((g->leds[i][1] * k) >> 8), (uint8_t)((g->leds[i][2] * k) >> 8), 0);
    }
    (void)ws2812_show(&s_strip);
}

static void leds_end_(void)
{
    if (s_strip_ok)
    {
        ws2812_clear(&s_strip);
        (void)ws2812_show(&s_strip);
        ws2812_deinit(&s_strip);
        s_strip_ok = false;
    }
    poom_led_rainbow_init();
    if (s_rainbow_was)
    {
        (void)poom_led_rainbow_start();
    }
}

/* ------------------------------------------------------------------ buttons and the save */

static void button_cb_(const poom_sbus_msg_t *msg, void *ctx)
{
    button_event_msg_t ev;
    (void)ctx;
    if (!s_active || (msg == NULL) || (msg->len < sizeof(ev)))
    {
        return;
    }
    (void)memcpy(&ev, msg->data, sizeof(ev));
    if (ev.event != BUTTON_PRESS_DOWN)
    {
        return;
    }
    uint8_t b;
    switch (ev.button)
    {
        case BUTTON_A: b = PB_A; break;
        case BUTTON_B: b = PB_B; break;
        case BUTTON_UP: b = PB_UP; break;
        case BUTTON_DOWN: b = PB_DOWN; break;
        case BUTTON_LEFT: b = PB_LEFT; break;
        case BUTTON_RIGHT: b = PB_RIGHT; break;
        default: return;
    }
    portENTER_CRITICAL(&s_lock);
    const uint8_t next = (uint8_t)((s_head + 1U) % sizeof(s_press));
    if (next != s_tail)
    {
        s_press[s_head] = b;
        s_head = next;
    }
    portEXIT_CRITICAL(&s_lock);
}

static void save_(const pb_t *g)
{
    nvs_handle_t h;
    if (nvs_open(PBX_NVS, NVS_READWRITE, &h) == ESP_OK)
    {
        (void)nvs_set_u8(h, "leds", g->lights);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

static void load_(pb_t *g)
{
    nvs_handle_t h;
    if (nvs_open(PBX_NVS, NVS_READONLY, &h) == ESP_OK)
    {
        (void)nvs_get_u8(h, "leds", &g->lights);
        nvs_close(h);
        g->lights = (g->lights > 2U) ? 0U : g->lights;
    }
}

/* ------------------------------------------------------------------ his life */

static void finish_(void)
{
    s_active = false;
    if (s_subscribed)
    {
        (void)poom_sbus_unsubscribe_cb("input/button", button_cb_, "menu_poombox");
        s_subscribed = false;
    }
    heap_caps_free(s_shown);
    s_shown = NULL;
    heap_caps_free(s_g);
    s_g = NULL;
    const uint8_t token = 1U;
    (void)poom_sbus_publish(PBX_MENU_RESUME, &token, sizeof(token), 0);
}

static void task_(void *arg)
{
    pb_t *const g = s_g;
    (void)arg;
    leds_begin_();
    const bool found = poom_imu_stream_try_init();     /* wakes the chip, and puts it on the firmware's list */
    const bool fast = wire_fast_();
    bool chip = found && imu_start_();
    pb_init(g, esp_random(), (uint32_t)(esp_timer_get_time() / 1000LL));
    load_(g);
    g->fast_wire = fast;
    g->no_chip = !chip;
    s_shown_ok = false;
    ESP_LOGI(PBX_TAG, "wire %s, motion chip %s", fast ? "fast" : "slow", chip ? "ok" : "missing");

    int64_t next = esp_timer_get_time();
    int64_t second = next;
    int64_t retry = 0;
    uint8_t frames = 0U;
    uint8_t misses = 0U;
    while (!g->quit)
    {
        const int64_t t = esp_timer_get_time();
        if (chip)
        {
            if (imu_collect_(g))
            {
                misses = 0U;
            }
            else if (++misses > 10U)
            {
                chip = false;
                g->no_chip = true;
                retry = t + 3000000LL;
            }
        }
        else if (t > retry)
        {
            retry = t + 3000000LL;
            chip = imu_start_();
            g->no_chip = !chip;
            misses = 0U;
        }
        for (;;)
        {
            portENTER_CRITICAL(&s_lock);
            const bool any = (s_tail != s_head);
            const uint8_t b = s_press[s_tail];
            if (any)
            {
                s_tail = (uint8_t)((s_tail + 1U) % sizeof(s_press));
            }
            portEXIT_CRITICAL(&s_lock);
            if (!any)
            {
                break;
            }
            pb_press(g, b, (uint32_t)(esp_timer_get_time() / 1000LL));
        }
        /* work out the beat for up to 10 ms a frame, so he gets it as fast as he can without dropping frames */
        const int64_t think_until = esp_timer_get_time() + 10000LL;
        for (int i = 0; (i < 12) && !pb_think(g, 8) && g->thinking && (esp_timer_get_time() < think_until); ++i)
        {
        }
        pb_tick(g, esp_timer_get_time());
        leds_push_(g);
        screen_push_(g->fb);

        ++frames;
        const int64_t end = esp_timer_get_time();
        if ((end - second) >= 1000000LL)
        {
            g->fps = frames;
            frames = 0U;
            second = end;
        }
        next += PBX_FRAME_US;
        if (next < end)
        {
            next = end;
        }
        const TickType_t rest = pdMS_TO_TICKS((uint32_t)((next - end) / 1000LL));
        vTaskDelay((rest > 0U) ? rest : 1U);
    }

    /* ---- leaving: everything back the way it was ---- */
    s_active = false;
    save_(g);
    (void)imu_write_(0x0AU, 0x00U);
    wire_slow_();
    (void)poom_imu_stream_try_init();
    leds_end_();
    poom_arduboy_set_x_shift((int8_t)POOM_ARDUBOY_OLED_X_SHIFT);   /* also makes the firmware redraw everything */
    poom_arduboy_clear();
    poom_arduboy_display();
    s_task = NULL;
    finish_();
    vTaskDelete(NULL);
}

void menu_poombox_show(void)
{
    if (s_task != NULL)
    {
        return;
    }
    s_g = (pb_t *)heap_caps_calloc(1U, sizeof(pb_t), MALLOC_CAP_8BIT);
    s_shown = (uint8_t *)heap_caps_calloc(1U, PB_W * PB_H / 8, MALLOC_CAP_8BIT);
    s_head = 0U;
    s_tail = 0U;
    if ((s_g == NULL) || (s_shown == NULL))
    {
        finish_();
        return;
    }
    s_active = true;
    s_subscribed = poom_sbus_subscribe_cb("input/button", button_cb_, "menu_poombox");
    if (!s_subscribed || (xTaskCreate(task_, "poombox", PBX_STACK, NULL, PBX_PRIO, &s_task) != pdPASS))
    {
        s_task = NULL;
        finish_();
    }
}
