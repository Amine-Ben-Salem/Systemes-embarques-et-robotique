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
melody_t ALARM_MELODY = {
    .notes  = fire_alarm_melody,
    .tempo  = fire_alarm_tempo,
    .length = sizeof(fire_alarm_melody) / sizeof(uint16_t),
};

