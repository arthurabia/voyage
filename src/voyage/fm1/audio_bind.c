#include "voyage_app.h"

#define VOYAGE_SAMPLE_RATE 44100

typedef struct {
    uint8_t wave;
    uint8_t decay;
    uint8_t filter_env;
    uint8_t detune;
} timbre;

static const timbre TIMBRES[VOYAGE_WAVES] = {
    {0, 30, 55, 3},
    {3, 90, 25, 2},
    {2, 60, 80, 8},
    {0, 8, 35, 10},
    {1, 75, 65, 5}
};

typedef struct {
    uint32_t phase;
    uint32_t inc;
    uint8_t note;
    uint8_t vel;
    uint8_t active;
    uint8_t releasing;
    uint16_t env;
    int32_t lp;
} voice;

static voice voices[VOYAGE_VOICES];
static uint32_t drum_rng = 0x1234abcdu;
static uint32_t step_pos;
static uint32_t step_counter;
static uint8_t drum_pending;

static uint32_t note_inc(uint8_t note)
{
    uint32_t freq = 440u << 12;
    int8_t semi = (int8_t)(note - 69);
    while (semi > 0) { freq = freq * 106u / 100u; semi--; }
    while (semi < 0) { freq = freq * 100u / 106u; semi++; }
    return (uint32_t)(((uint64_t)freq << 20) / VOYAGE_SAMPLE_RATE);
}

static int16_t osc_sample(uint8_t wave, uint32_t phase)
{
    uint32_t p = phase >> 24;
    switch (wave % VOYAGE_WAVES) {
    case 0: return (int16_t)(((int32_t)p - 128) * 2);
    case 1: return (int16_t)((int32_t)p * 4 - 512);
    case 2: return p < 128 ? 255 : -255;
    case 3: return (int16_t)(((int32_t)p - 128) * 2);
    default: return ((phase >> 16) & 1) ? 200 : -200;
    }
}

void voyage_app_note_on(uint8_t degree, uint8_t velocity)
{
    for (unsigned i = 0; i < VOYAGE_VOICES; i++) {
        if (!voices[i].active || voices[i].releasing) {
            voices[i].active = 1;
            voices[i].releasing = 0;
            voices[i].note = degree;
            voices[i].vel = velocity;
            voices[i].inc = note_inc(degree);
            voices[i].env = 65535;
            voices[i].lp = 0;
            return;
        }
    }
    voices[0].note = degree;
    voices[0].vel = velocity;
    voices[0].inc = note_inc(degree);
    voices[0].env = 65535;
    voices[0].releasing = 0;
    voices[0].active = 1;
}

void voyage_app_note_off(uint8_t degree)
{
    for (unsigned i = 0; i < VOYAGE_VOICES; i++)
        if (voices[i].active && !voices[i].releasing && voices[i].note == degree)
            voices[i].releasing = 1;
}

void voyage_app_oneshot(uint8_t zone)
{
    (void)zone;
    drum_rng = drum_rng * 1664525u + 1013904223u;
}

static int16_t drum_hit(uint8_t mask)
{
    drum_rng = drum_rng * 1664525u + 1013904223u;
    int16_t n = (int16_t)(drum_rng >> 16);
    int32_t s = 0;
    if (mask & 1)
        s += 4000 - (int32_t)(drum_rng % 2500);
    if (mask & 2)
        s += n / 3;
    if (mask & 4)
        s += n / 8;
    return (int16_t)(s / 2);
}

void voyage_app_audio(const voyage_state *st, int32_t *block, unsigned frames)
{
    const timbre *tm = &TIMBRES[st->wave % VOYAGE_WAVES];
    uint8_t level = st->drum_level;
    uint32_t step_len = (uint32_t)(VOYAGE_SAMPLE_RATE * 60u / ((uint32_t)st->tempo_bpm * 4u));
    for (unsigned f = 0; f < frames; f++) {
        if (level && step_pos >= step_len) {
            step_pos -= step_len;
            drum_pending = voyage_drum_mask(level, step_counter++);
        }
        int32_t mix = 0;
        for (unsigned v = 0; v < VOYAGE_VOICES; v++) {
            voice *vc = &voices[v];
            if (!vc->active)
                continue;
            vc->phase += vc->inc;
            if (vc->releasing) {
                if (vc->env > 900) vc->env -= 900; else { vc->env = 0; vc->active = 0; continue; }
            } else if (vc->env > 65535 - 4000) {
                vc->env = 65535;
            } else {
                vc->env += 4000;
                uint16_t sustain = (uint16_t)(65535 * (100 - tm->decay) / 100);
                if (vc->env > sustain && !vc->releasing) {
                    uint16_t d = (uint16_t)(vc->env - sustain);
                    vc->env = (uint16_t)(sustain + d * 97 / 100);
                }
            }
            int32_t s = osc_sample(tm->wave, vc->phase)
                      + osc_sample(tm->wave, vc->phase + (vc->inc >> tm->detune));
            int32_t cutoff = st->cutoff * 255 / 100 + (int32_t)(vc->env >> 16) * tm->filter_env * 2;
            if (cutoff > 255) cutoff = 255;
            vc->lp += (s - vc->lp) * cutoff / 256;
            mix += vc->lp * vc->vel * vc->env / 127 / 65535;
        }
        if (drum_pending) {
            mix += drum_hit(drum_pending) * level / 100;
            drum_pending = 0;
        }
        step_pos++;
        int64_t out = (int64_t)mix * st->volume * 4096 / 100;
        block[f] = out > 8388607 ? 8388607 : out < -8388608 ? -8388608 : (int32_t)out;
    }
}
