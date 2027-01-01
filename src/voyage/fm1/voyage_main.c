#include "voyage_app.h"

#ifdef VOYAGE_FM1_SDK
#include "fm1.h"
#include "fm1_engine_control.h"

static uint16_t fb[VOYAGE_FB_W * VOYAGE_FB_H];
static int32_t mono[FM1_BLOCK_FRAMES];
static uint32_t step_clock;
static uint32_t step_counter;

FM1_AUDIO_CODE int fm1_engine_render(int32_t *output, unsigned frames)
{
    if (!output || frames != FM1_BLOCK_FRAMES)
        return -1;
    voyage_app_audio(&g_voyage, mono, FM1_BLOCK_FRAMES);
    for (unsigned i = 0; i < FM1_BLOCK_FRAMES; i++) {
        output[2 * i] = mono[i];
        output[2 * i + 1] = mono[i];
    }
    return 0;
}

void voyage_control_tick(void)
{
    struct fm1_controls c;
    fm1_controls_read(&c);
    int8_t enc[VOYAGE_NENC];
    for (unsigned i = 0; i < VOYAGE_NENC; i++)
        enc[i] = (int8_t)c.encoders[i];
    voyage_panel_poll(&g_voyage, enc, c.knob, c.buttons, c.keys);

    uint32_t step_len_ms = 60000u / ((uint32_t)g_voyage.tempo_bpm * 4u);
    uint32_t now = fm1_millis();
    while ((uint32_t)(now - step_clock) >= step_len_ms) {
        step_clock += step_len_ms;
        voyage_app_tick(&g_voyage, step_counter++);
    }

    voyage_app_draw(&g_voyage, fb, step_counter);
    fm1_screen_blit(0, 0, VOYAGE_FB_W, VOYAGE_FB_H, fb, VOYAGE_FB_W * VOYAGE_FB_H);
}

void fm1_app_init(void)
{
    voyage_app_init();
    fm1_controls_init();
    fm1_screen_init();
}

void fm1_app_midi_received(unsigned source, const uint8_t *message, size_t bytes)
{
    (void)source;
    if (bytes == 3 && (message[0] & 0xf0) == 0x90 && message[2]) {
        uint8_t degree = (uint8_t)(message[1] - 24);
        if (degree < 27)
            voyage_app_note_on(degree, message[2]);
    } else if (bytes == 3 && ((message[0] & 0xf0) == 0x90 || (message[0] & 0xf0) == 0x80)) {
        uint8_t degree = (uint8_t)(message[1] - 24);
        if (degree < 27)
            voyage_app_note_off(degree);
    }
}
#endif
