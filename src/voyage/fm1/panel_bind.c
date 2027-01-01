#include "voyage_app.h"

voyage_state g_voyage;
static uint8_t loop_enabled = 1;
static uint8_t held_keys[27];
static uint8_t octave_shift;
static uint8_t prev_buttons;

uint8_t voyage_loop_enabled(void)
{
    return loop_enabled;
}

void voyage_app_init(void)
{
    voyage_init(&g_voyage);
    loop_enabled = 1;
    octave_shift = 0;
    prev_buttons = 0;
    for (unsigned i = 0; i < 27; i++)
        held_keys[i] = 0;
}

static uint8_t adc_to_volume(uint16_t raw)
{
    uint32_t v = (uint32_t)raw * VOYAGE_VOLUME_CAP / 1023u;
    if (v > VOYAGE_VOLUME_CAP)
        v = VOYAGE_VOLUME_CAP;
    return (uint8_t)v;
}

void voyage_panel_poll(voyage_state *st, const int8_t enc[VOYAGE_NENC], uint16_t master_raw,
                       uint32_t buttons, uint32_t keys)
{
    st->volume = adc_to_volume(master_raw);
    if (enc[VOYAGE_ENC_PROGRAM])
        voyage_on_encoder(st, ENC_PROGRAM, enc[VOYAGE_ENC_PROGRAM]);
    if (enc[VOYAGE_ENC_SELECT])
        voyage_on_encoder(st, ENC_SELECT, enc[VOYAGE_ENC_SELECT]);
    if (enc[VOYAGE_ENC_ALGORITHM])
        voyage_on_encoder(st, ENC_ALGORITHM, enc[VOYAGE_ENC_ALGORITHM]);
    if (enc[VOYAGE_ENC_KNOB1])
        voyage_on_encoder(st, ENC_KNOB1, enc[VOYAGE_ENC_KNOB1]);
    if (enc[VOYAGE_ENC_KNOB2])
        voyage_on_encoder(st, ENC_KNOB2, enc[VOYAGE_ENC_KNOB2]);
    if (enc[VOYAGE_ENC_KNOB3])
        voyage_on_encoder(st, ENC_KNOB3, enc[VOYAGE_ENC_KNOB3]);
    if (enc[VOYAGE_ENC_KNOB4])
        voyage_on_encoder(st, ENC_KNOB4, enc[VOYAGE_ENC_KNOB4]);

    uint8_t pressed = (uint8_t)(buttons & 0x1f);
    uint8_t rising = (uint8_t)(pressed & ~prev_buttons);
    prev_buttons = pressed;
    if (rising & (1u << VOYAGE_BTN_ARP))
        loop_enabled = !loop_enabled;
    if (rising & (1u << VOYAGE_BTN_OCT_DOWN)) {
        if (octave_shift > 0) octave_shift--;
    }
    if (rising & (1u << VOYAGE_BTN_OCT_UP)) {
        if (octave_shift < 3) octave_shift++;
    }
    if (rising & (1u << VOYAGE_BTN_ONESHOT))
        voyage_app_oneshot(voyage_zone(st->height));

    for (unsigned i = 0; i < 27; i++) {
        uint8_t down = (uint8_t)((keys >> i) & 1u);
        if (down && !held_keys[i]) {
            held_keys[i] = 1;
            voyage_app_note_on((uint8_t)(i + octave_shift * 7), 100);
        } else if (!down && held_keys[i]) {
            held_keys[i] = 0;
            voyage_app_note_off((uint8_t)(i + octave_shift * 7));
        }
    }
}

static uint8_t seq_note;
static uint8_t seq_active;

void voyage_app_tick(voyage_state *st, uint32_t step)
{
    if (!loop_enabled)
        return;
    voyage_event ev;
    voyage_step(st, step, &ev);
    if (seq_active)
        voyage_app_note_off(seq_note);
    seq_active = 0;
    if (ev.note && ev.velocity) {
        voyage_app_note_on(ev.note, ev.velocity);
        seq_note = ev.note;
        seq_active = 1;
    }
}
