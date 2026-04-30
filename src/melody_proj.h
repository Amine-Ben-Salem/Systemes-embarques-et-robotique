#ifndef MELODY_PROJ_H
#define MELODY_PROJ_H

#include <audio/play_melody.h>

static const uint16_t fire_alarm_melody[] = {

    // HI-LO classique
    NOTE_A4, NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,

    NOTE_A4, NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,

    // Variation rapide
    NOTE_A4, NOTE_E5, NOTE_A4, NOTE_E5,
    NOTE_A4, NOTE_E5, NOTE_A4, NOTE_E5,

    // Sweep montée
    NOTE_A4, NOTE_B4, NOTE_C5, NOTE_D5,
    NOTE_E5, NOTE_D5, NOTE_C5, NOTE_B4,

    // Sweep descente
    NOTE_E5, NOTE_D5, NOTE_C5, NOTE_B4,
    NOTE_A4, NOTE_G4, NOTE_F4, NOTE_E4,

    // Pulse rapide (urgence)
    NOTE_E5, 0, NOTE_E5, 0,
    NOTE_E5, 0, NOTE_E5, 0,

    // Pause courte
    0,0,0,0,

    // Reprise HI-LO
    NOTE_A4, NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,

    NOTE_A4, NOTE_A4, NOTE_A4, NOTE_A4,
    NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5
};

static const float fire_alarm_tempo[] = {

    // HI-LO lent
    8,8,8,8,
    8,8,8,8,

    8,8,8,8,
    8,8,8,8,

    // Variation rapide
    4,4,4,4,
    4,4,4,4,

    // Sweep montée
    6,6,6,6,
    6,6,6,6,

    // Sweep descente
    6,6,6,6,
    6,6,6,6,

    // Pulse urgence
    2,2,2,2,
    2,2,2,2,

    // Pause
    2,2,2,2,

    // Reprise HI-LO
    8,8,8,8,
    8,8,8,8,

    8,8,8,8,
    8,8,8,8
};


static const melody_t fire_alarm_struct = {
    .notes = fire_alarm_melody,
    .tempo = fire_alarm_tempo,
    .length = sizeof(fire_alarm_melody)/sizeof(uint16_t),
};

static const melody_t* ALARM = &fire_alarm_struct;  // Pointeur vers la structure

#endif /* MELODY_PROJ_H */
