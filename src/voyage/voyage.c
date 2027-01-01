#include "voyage.h"

static const int8_t SCALES[VOYAGE_SCALES][12] = {
    {0, 2, 4, 7, 9, -1, -1, -1, -1, -1, -1, -1},
    {0, 3, 5, 7, 10, -1, -1, -1, -1, -1, -1, -1},
    {0, 2, 3, 5, 7, 9, 10, -1, -1, -1, -1, -1},
    {0, 2, 4, 5, 7, 9, 11, -1, -1, -1, -1, -1},
    {0, 2, 3, 5, 7, 8, 10, -1, -1, -1, -1, -1},
    {0, 2, 4, 7, 9, 11, -1, -1, -1, -1, -1, -1},
    {0, 1, 3, 5, 7, 8, 10, -1, -1, -1, -1, -1},
    {0, 2, 4, 6, 7, 9, 11, -1, -1, -1, -1, -1}
};

static const uint8_t PATTERNS[VOYAGE_PATTERNS][VOYAGE_STEPS] = {
    {0, 255, 2, 255, 4, 255, 2, 255, 0, 255, 2, 255, 4, 5, 4, 2},
    {0, 0, 255, 2, 255, 4, 255, 4, 2, 255, 0, 255, 255, 2, 255, 255},
    {4, 255, 3, 2, 255, 0, 255, 2, 3, 255, 4, 255, 5, 255, 4, 255},
    {0, 255, 255, 255, 2, 255, 255, 255, 4, 255, 255, 255, 2, 255, 1, 255},
    {0, 2, 4, 5, 4, 2, 0, 255, 0, 2, 4, 5, 7, 5, 4, 2},
    {2, 255, 2, 255, 4, 255, 4, 255, 5, 255, 5, 255, 4, 2, 0, 255},
    {0, 255, 4, 255, 3, 255, 2, 255, 0, 255, 4, 255, 5, 4, 2, 255},
    {0, 0, 2, 0, 4, 4, 2, 2, 5, 5, 4, 4, 2, 2, 0, 0}
};

static const uint16_t DRUMS[VOYAGE_DRUM_PATTERNS][VOYAGE_STEPS] = {
    {0x1, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0x4},
    {0x1, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x2, 0x1, 0x0, 0x0, 0x4, 0x0, 0x0, 0x2, 0x0},
    {0x1, 0x4, 0x0, 0x0, 0x2, 0x0, 0x4, 0x0, 0x1, 0x4, 0x0, 0x0, 0x2, 0x4, 0x0, 0x2},
    {0x1, 0x0, 0x4, 0x0, 0x2, 0x0, 0x4, 0x0, 0x1, 0x4, 0x0, 0x0, 0x2, 0x0, 0x4, 0x4},
    {0x5, 0x4, 0x1, 0x0, 0x2, 0x0, 0x4, 0x1, 0x5, 0x4, 0x0, 0x0, 0x2, 0x4, 0x1, 0x2},
    {0x5, 0x5, 0x1, 0x5, 0x2, 0x5, 0x4, 0x1, 0x5, 0x5, 0x1, 0x5, 0x6, 0x5, 0x4, 0x2}
};

static uint32_t rng_state = 0x2545F491u;

static uint8_t rng_next(void)
{
    rng_state = rng_state * 1664525u + 1013904223u;
    return (uint8_t)(rng_state >> 24);
}

void voyage_init(voyage_state *st)
{
    st->root = 48;
    st->scale = 0;
    st->pattern = 0;
    st->tempo_bpm = VOYAGE_DEFAULT_TEMPO;
    st->day_night = 100;
    st->drum_level = 0;
    st->density = 4;
    st->wave = 0;
    st->height = 0;
    st->cutoff = 60;
    st->volume = VOYAGE_VOLUME_CAP;
}

static uint8_t clamp100(int v)
{
    if (v < 0) return 0;
    if (v > 100) return 100;
    return (uint8_t)v;
}

void voyage_on_encoder(voyage_state *st, uint8_t encoder, int delta)
{
    switch (encoder) {
    case ENC_MASTER:
        st->volume = clamp100((int)st->volume + delta);
        if (st->volume > VOYAGE_VOLUME_CAP)
            st->volume = VOYAGE_VOLUME_CAP;
        break;
    case ENC_PROGRAM:
        st->wave = (uint8_t)(((int)st->wave + delta) % VOYAGE_WAVES + VOYAGE_WAVES) % VOYAGE_WAVES;
        break;
    case ENC_SELECT:
        st->scale = (uint8_t)(((int)st->scale + delta) % VOYAGE_SCALES + VOYAGE_SCALES) % VOYAGE_SCALES;
        break;
    case ENC_ALGORITHM:
        st->drum_level = clamp100((int)st->drum_level + delta * 10);
        break;
    case ENC_KNOB1: {
        int v = (int)st->height + delta * 10;
        v %= 101;
        if (v < 0)
            v += 101;
        st->height = (uint8_t)v;
        break;
    }
    case ENC_KNOB2:
        st->cutoff = clamp100((int)st->cutoff + delta * 10);
        break;
    case ENC_KNOB3:
        st->tempo_bpm = (uint16_t)(st->tempo_bpm + delta * 5);
        if (st->tempo_bpm < 30) st->tempo_bpm = 30;
        if (st->tempo_bpm > 300) st->tempo_bpm = 300;
        break;
    case ENC_KNOB4:
        st->day_night = clamp100((int)st->day_night + delta * 10);
        break;
    default:
        break;
    }
}

uint8_t voyage_scale_note(const voyage_state *st, uint8_t degree)
{
    uint8_t octave = degree / 12;
    uint8_t pc = degree % 12;
    int8_t semi = SCALES[st->scale][pc];
    if (semi < 0)
        semi = SCALES[st->scale][pc - 1] + 1;
    return (uint8_t)(st->root + octave * 12 + semi);
}

uint8_t voyage_zone(uint8_t height)
{
    if (height < 34) return VOYAGE_ZONE_TRAIN;
    if (height < 67) return VOYAGE_ZONE_PLANE;
    return VOYAGE_ZONE_ROCKET;
}

uint8_t voyage_drum_pattern_index(uint8_t level)
{
    if (level == 0)
        return 255;
    uint8_t idx = (uint8_t)(((uint16_t)level - 1) * VOYAGE_DRUM_PATTERNS / 100);
    if (idx >= VOYAGE_DRUM_PATTERNS)
        idx = VOYAGE_DRUM_PATTERNS - 1;
    return idx;
}

uint8_t voyage_drum_mask(uint8_t level, uint32_t step)
{
    uint8_t idx = voyage_drum_pattern_index(level);
    if (idx == 255)
        return 0;
    uint8_t mask = (uint8_t)(DRUMS[idx][step % VOYAGE_STEPS] & 0x7);
    if (level == 100 && (step % 2) == 1)
        mask |= 0x4;
    return mask;
}

void voyage_step(const voyage_state *st, uint32_t step, voyage_event *ev)
{
    uint32_t s = step % VOYAGE_STEPS;
    uint8_t degree = PATTERNS[st->pattern][s];
    uint8_t density = st->density;
    if (density < 2) density = 2;
    if (density > 8) density = 8;
    if (s % (VOYAGE_STEPS / density) != 0 && st->day_night < 100) {
        if (rng_next() % 100 >= st->day_night) {
            degree = (uint8_t)(rng_next() % (density * 2));
        }
    }
    if (degree == 255) {
        if (st->day_night < 100 && rng_next() % 100 < (100 - st->day_night) / 2) {
            degree = (uint8_t)(rng_next() % (density * 2));
        } else {
            degree = 255;
        }
    }
    if (degree == 255) {
        ev->note = 0;
        ev->velocity = 0;
        ev->is_drum = 0;
    } else {
        uint32_t len = density * 2;
        uint32_t pos = step % (len * 2 - 2);
        uint8_t arp_degree;
        if (pos < len)
            arp_degree = (uint8_t)(pos % len);
        else
            arp_degree = (uint8_t)(len * 2 - 2 - pos);
        uint8_t oct = (uint8_t)(st->height * 3 / 100);
        voyage_state tmp = *st;
        tmp.root = (uint8_t)(st->root + oct * 12);
        if (st->day_night >= 50 || rng_next() % 100 < st->day_night)
            ev->note = voyage_scale_note(&tmp, (uint8_t)((degree + arp_degree) % len));
        else
            ev->note = voyage_scale_note(&tmp, (uint8_t)(rng_next() % len));
        ev->velocity = (uint8_t)(70 + (st->day_night / 10));
        ev->is_drum = 0;
    }
    ev->drum_mask = voyage_drum_mask(st->drum_level, step);
}

static int32_t osc(uint8_t wave, uint32_t phase)
{
    uint32_t p = phase >> 24;
    switch (wave % VOYAGE_WAVES) {
    case 0: return (int32_t)(p < 128 ? p * 2 - 128 : (p - 128) * 2 - 128) * 127 / 128;
    case 1: return (int32_t)p * 255 / 128 - 255;
    case 2: return p < 128 ? 255 : -255;
    case 3: return (int32_t)p - 128;
    default: return ((phase >> 16) & 1) ? 255 : -255;
    }
}

int32_t voyage_render(const voyage_state *st, uint32_t *phase, uint8_t gate)
{
    uint32_t inc = (uint32_t)((uint64_t)440 * 120 * (1 << 8) / 48000);
    *phase += inc;
    int32_t s = osc(st->wave, *phase);
    static int32_t lp = 0;
    int32_t a = (int32_t)st->cutoff * 255 / 100;
    lp += (s - lp) * a / 256;
    if (!gate)
        lp = lp * 7 / 8;
    return lp * st->volume / 100;
}
