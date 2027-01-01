#ifndef VOYAGE_APP_H
#define VOYAGE_APP_H

#include "../voyage.h"
#include <stdint.h>

#define VOYAGE_FB_W 240
#define VOYAGE_FB_H 240
#define VOYAGE_VOICES 8

enum {
    VOYAGE_BTN_ARP = 0,
    VOYAGE_BTN_OCT_DOWN,
    VOYAGE_BTN_OCT_UP,
    VOYAGE_BTN_HOME,
    VOYAGE_BTN_ONESHOT,
    VOYAGE_BTN_COUNT
};

enum {
    VOYAGE_ENC_PROGRAM = 0,
    VOYAGE_ENC_SELECT,
    VOYAGE_ENC_ALGORITHM,
    VOYAGE_ENC_KNOB1,
    VOYAGE_ENC_KNOB2,
    VOYAGE_ENC_KNOB3,
    VOYAGE_ENC_KNOB4,
    VOYAGE_NENC
};

void voyage_app_init(void);
void voyage_panel_poll(voyage_state *st, const int8_t enc[VOYAGE_NENC], uint16_t master_raw,
                       uint32_t buttons, uint32_t keys);
void voyage_app_tick(voyage_state *st, uint32_t step);
void voyage_app_note_on(uint8_t degree, uint8_t velocity);
void voyage_app_note_off(uint8_t degree);
void voyage_app_oneshot(uint8_t zone);
void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame);
void voyage_app_audio(const voyage_state *st, int32_t *block, unsigned frames);
uint8_t voyage_loop_enabled(void);

extern voyage_state g_voyage;

#endif
