#include "melody_proj.h"
#include <audio/play_melody.h>

static const uint16_t fire_alarm_melody[] = {
    NOTE_A4, NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,
    NOTE_A4, NOTE_E5, NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5, NOTE_A4, NOTE_E5,
    NOTE_E5, 0, NOTE_E5, 0,
    NOTE_E5, 0, NOTE_E5, 0,
    NOTE_A4, NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,
};

static const float fire_alarm_tempo[] = {
    8,8,8,8,
    8,8,8,8,
    4,4,4,4,
    4,4,4,4,
    2,2,2,2,
    2,2,2,2,
    8,8,8,8,
    8,8,8,8,
};

// Definition of the alarm melody, played when there's an obstacle detected by the IR sensors in the RUN mode
melody_t RUN_MELODY = {
    .notes  = fire_alarm_melody,
    .tempo  = fire_alarm_tempo,
    .length = sizeof(fire_alarm_melody) / sizeof(uint16_t),
};

// ============================================================
// Wayback melody (used for reverse path mode)
// ============================================================

static const uint16_t wayback_melody[] = {
    NOTE_C5, NOTE_E5, NOTE_G5, NOTE_C6,
    NOTE_G5, NOTE_E5, NOTE_C5, 0,
    NOTE_D5, NOTE_F5, NOTE_A5, NOTE_D6,
    NOTE_A5, NOTE_F5, NOTE_D5, 0,
    NOTE_E5, NOTE_G5, NOTE_C6, NOTE_G5,
    NOTE_E5, NOTE_C6, NOTE_B5, NOTE_A5,
    NOTE_G5, NOTE_A5, NOTE_B5, NOTE_C6,
    NOTE_C6, 0, NOTE_C6, 0
};

static const float wayback_tempo[] = {
    6,6,6,3,
    6,6,6,2,
    6,6,6,3,
    6,6,6,2,
    6,6,6,6,
    6,6,6,6,
    6,6,6,4,
    8,4,8,4
};

// Definition of the wayback melody, played when entering reverse/path replay mode
melody_t WAYBACK_MELODY = {
    .notes  = wayback_melody,
    .tempo  = wayback_tempo,
    .length = sizeof(wayback_melody) / sizeof(uint16_t),
};

