#ifndef VOYAGE_H
#define VOYAGE_H

#include <stdint.h>

enum {
    VOYAGE_SCALES = 8,
    VOYAGE_STEPS = 16,
    VOYAGE_PATTERNS = 8,
    VOYAGE_DRUM_PATTERNS = 6,
    VOYAGE_WAVES = 5,
    VOYAGE_ZONE_TRAIN = 0,
    VOYAGE_ZONE_PLANE = 1,
    VOYAGE_ZONE_ROCKET = 2,
    VOYAGE_VOLUME_CAP = 70,
    VOYAGE_DEFAULT_TEMPO = 90
};

enum {
    ENC_MASTER = 0,
    ENC_PROGRAM,
    ENC_SELECT,
    ENC_ALGORITHM,
    ENC_KNOB1,
    ENC_KNOB2,
    ENC_KNOB3,
    ENC_KNOB4
};

typedef struct {
    uint8_t root;
    uint8_t scale;
    uint8_t pattern;
    uint16_t tempo_bpm;
    uint8_t day_night;
    uint8_t drum_level;
    uint8_t density;
    uint8_t wave;
    uint8_t height;
    uint8_t cutoff;
    uint8_t volume;
} voyage_state;

typedef struct {
    uint8_t note;
    uint8_t velocity;
    uint8_t drum_mask;
    uint8_t is_drum;
} voyage_event;

void voyage_init(voyage_state *st);
void voyage_on_encoder(voyage_state *st, uint8_t encoder, int delta);
uint8_t voyage_scale_note(const voyage_state *st, uint8_t degree);
uint8_t voyage_zone(uint8_t height);
uint8_t voyage_drum_pattern_index(uint8_t level);
uint8_t voyage_drum_mask(uint8_t level, uint32_t step);
void voyage_step(const voyage_state *st, uint32_t step, voyage_event *ev);
int32_t voyage_render(const voyage_state *st, uint32_t *phase, uint8_t gate);

#endif
