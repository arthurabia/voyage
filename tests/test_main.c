#include "../src/voyage/voyage.h"
#include "../src/voyage/fm1/voyage_app.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    voyage_state st;
    voyage_init(&st);

    assert(st.tempo_bpm == VOYAGE_DEFAULT_TEMPO);
    assert(st.day_night == 100);
    assert(st.drum_level == 0);
    assert(st.volume == VOYAGE_VOLUME_CAP);

    voyage_on_encoder(&st, ENC_MASTER, 50);
    assert(st.volume == VOYAGE_VOLUME_CAP);
    voyage_on_encoder(&st, ENC_MASTER, -100);
    assert(st.volume == 0);

    voyage_on_encoder(&st, ENC_KNOB1, 15);
    assert(st.height == 30 && voyage_zone(st.height) == VOYAGE_ZONE_TRAIN);
    voyage_on_encoder(&st, ENC_KNOB1, 15);
    assert(st.height == 60 && voyage_zone(st.height) == VOYAGE_ZONE_PLANE);
    voyage_on_encoder(&st, ENC_KNOB1, 20);
    assert(st.height == 100 && voyage_zone(st.height) == VOYAGE_ZONE_ROCKET);
    voyage_on_encoder(&st, ENC_KNOB1, 5);
    assert(st.height == 100 && voyage_zone(st.height) == VOYAGE_ZONE_ROCKET);
    voyage_on_encoder(&st, ENC_KNOB1, 5);
    assert(st.height == 100);

    assert(voyage_drum_pattern_index(0) == 255);
    assert(voyage_drum_mask(0, 0) == 0);
    assert(voyage_drum_pattern_index(1) == 0);
    assert(voyage_drum_pattern_index(100) == VOYAGE_DRUM_PATTERNS - 1);
    assert(voyage_drum_mask(100, 1) & 0x4);

    voyage_state day;
    voyage_init(&day);
    day.day_night = 100;
    voyage_event a, b;
    voyage_step(&day, 0, &a);
    voyage_step(&day, 0, &b);
    assert(a.note == b.note);
    assert(a.note == voyage_scale_note(&day, 0));
    assert(a.velocity > 0);

    voyage_state night;
    voyage_init(&night);
    night.day_night = 0;
    int all_in_scale = 1;
    for (uint32_t s = 0; s < 64; s++) {
        voyage_event ev;
        voyage_step(&night, s, &ev);
        if (ev.note == 0)
            continue;
        int ok = 0;
        for (uint8_t d = 0; d < 24; d++)
            if (voyage_scale_note(&night, d) == ev.note)
                ok = 1;
        if (!ok)
            all_in_scale = 0;
    }
    assert(all_in_scale);

    voyage_on_encoder(&st, ENC_SELECT, 1);
    assert(st.scale == 1);
    voyage_on_encoder(&st, ENC_PROGRAM, 1);
    assert(st.wave == 1);
    voyage_on_encoder(&st, ENC_KNOB3, 100);
    assert(st.tempo_bpm == 150);

    uint32_t phase = 0;
    int32_t s1 = voyage_render(&st, &phase, 1);
    assert(s1 >= -255 * VOYAGE_VOLUME_CAP / 100 - 1 && s1 <= 255 * VOYAGE_VOLUME_CAP / 100 + 1);

    voyage_app_init();
    assert(g_voyage.volume == VOYAGE_VOLUME_CAP);
    assert(voyage_loop_enabled());
    int8_t enc[VOYAGE_NENC] = {0};
    enc[VOYAGE_ENC_KNOB1] = 50;
    voyage_panel_poll(&g_voyage, enc, 4095, 0, 0);
    assert(g_voyage.height == 100);
    assert(g_voyage.volume == VOYAGE_VOLUME_CAP);
    voyage_panel_poll(&g_voyage, enc, 0, 0, 0);
    assert(g_voyage.volume == 0);
    voyage_panel_poll(&g_voyage, enc, 4095, 1u << VOYAGE_BTN_ARP, 0);
    assert(!voyage_loop_enabled());
    voyage_panel_poll(&g_voyage, enc, 4095, 0, 1u);
    voyage_app_note_on(0, 100);
    voyage_panel_poll(&g_voyage, enc, 4095, 0, 0);
    voyage_app_note_off(0);

    uint16_t fb[VOYAGE_FB_W * VOYAGE_FB_H];
    voyage_app_draw(&g_voyage, fb, 0);
    voyage_app_draw(&g_voyage, fb, 120);
    g_voyage.day_night = 0;
    voyage_app_draw(&g_voyage, fb, 240);

    int32_t block[64];
    memset(block, 0, sizeof(block));
    voyage_app_audio(&g_voyage, block, 64);

    printf("all voyage tests passed\n");
    return 0;
}
