#include <sensors/proximity.h>
#include <ch.h>
#include <hal.h>
#include <math.h>
#include <stdlib.h>
#include <usbcfg.h>
#include <chprintf.h>
#include "proximity_proj.h"

#define MIN_DISTANCE 0
#define DEBUG_IR 1

static char id_IR = 0;

float min_distance(void){
    float distance = get_calibrated_prox(0);
    for (int i=0; i<PROXIMITY_NB_CHANNELS; i++) {
        if (get_calibrated_prox(i) >= distance) {
            distance = get_calibrated_prox(i);
            id_IR = i;
        }
    } 
    #if DEBUG_IR > 0
        chprintf((BaseSequentialStream *)&SDU1, "id_min: %d  IR4: %d\n\r", id_IR, get_calibrated_prox(4));
    #endif
    #if MIN_DISTANCE > 0
        if (distance < MIN_DISTANCE) {
            distance = MIN_DISTANCE;
        }
    #endif
    return distance;
}

