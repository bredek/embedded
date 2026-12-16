#pragma once

#include <stddef.h>

typedef struct {
    int freq_hz;        // 0 = пауза
    int ms;
} note_t;

void buzzer_init(void);
void buzzer_tone(int freq_hz, int ms);              // блокує на ms
void buzzer_play(const note_t *notes, size_t count);
