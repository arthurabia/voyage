#include "../src/voyage/fm1/voyage_app.h"
#include <string.h>

#ifdef __wasi__
#define EXPORT(name) __attribute__((export_name(name)))
#else
#define EXPORT(name)
#endif

static uint16_t fb[VOYAGE_FB_W * VOYAGE_FB_H];
static int32_t mono[2048];
static int8_t enc_buf[VOYAGE_NENC];
static uint32_t step_clock;
static uint32_t step_counter;

EXPORT("sim_init") void sim_init(void)
{
    voyage_app_init();
    step_clock = 0;
    step_counter = 0;
}

EXPORT("sim_state") voyage_state *sim_state(void)
{
    return &g_voyage;
}

EXPORT("sim_fb") uint16_t *sim_fb(void)
{
    return fb;
}

EXPORT("sim_enc") int8_t *sim_enc(void)
{
    return enc_buf;
}

EXPORT("sim_mono") int32_t *sim_mono(void)
{
    return mono;
}

EXPORT("sim_loop") uint8_t sim_loop(void)
{
    return voyage_loop_enabled();
}

EXPORT("sim_poll") void sim_poll(uint16_t master, uint32_t buttons, uint32_t keys)
{
    voyage_panel_poll(&g_voyage, enc_buf, master, buttons, keys);
}

EXPORT("sim_frame") void sim_frame(uint32_t ms)
{
    uint32_t step_len_ms = 60000u / ((uint32_t)g_voyage.tempo_bpm * 4u);
    while (ms - step_clock >= step_len_ms) {
        step_clock += step_len_ms;
        voyage_app_tick(&g_voyage, step_counter++);
    }
    voyage_app_draw(&g_voyage, fb, step_counter);
}

EXPORT("sim_audio") void sim_audio(uint32_t frames)
{
    if (frames > 2048)
        frames = 2048;
    voyage_app_audio(&g_voyage, mono, frames);
}
