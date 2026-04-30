#ifndef MELODY_PROJ_H
#define MELODY_PROJ_H

#include <audio/play_melody.h>

static const uint16_t fire_alarm_melody[] = {
    NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5,

    NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5
};
static const float fire_alarm_tempo[] = {
    6, 6,
    6, 6,
    6, 6,
    6, 6,

    6, 6,
    6, 6,
    6, 6,
    6, 6
};


const melody_t ALARM = 
    //ALARM
{
    .notes = fire_alarm_melody,
    .tempo = fire_alarm_tempo,
    .length = sizeof(fire_alarm_melody)/sizeof(uint16_t),

};

#endif /* MELODY_PROJ_H */
