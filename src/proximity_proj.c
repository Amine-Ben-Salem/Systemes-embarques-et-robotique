#include <sensors/proximity.h>
#include <ch.h>
#include <hal.h>
#include <math.h>
#include <stdlib.h>
#include <usbcfg.h>
#include <chprintf.h>
#include "proximity_proj.h"

#define MIN_VALUE_IR 30
#define DEBUG_IR 1

static int8_t id_IR = 0;
static int8_t id_IR_2nd = -1;

float min_distance(void){
    int value_ir = MIN_VALUE_IR;
    for (int i=0; i<PROXIMITY_NB_CHANNELS; i++) {
        if (get_calibrated_prox(i) >= value_ir) {
            id_IR = i;
            value_ir = get_calibrated_prox(id_IR);
        }
    } 
    if (id_IR == 2 ){
        if (get_calibrated_prox(1) > get_calibrated_prox(3)) {
            id_IR_2nd = 1;
        } else {
            id_IR_2nd = 3;
        }
    }
    if (id_IR == 5 ){
        if (get_calibrated_prox(4) > get_calibrated_prox(6)) {
            id_IR_2nd = 4;
        } else {
            id_IR_2nd = 6;
        }
    }
    #if DEBUG_IR > 0
        if (id_IR_2nd != -1) {
            chprintf((BaseSequentialStream *)&SDU1, "id_min: %d  value: %d  id_2nd: %d  value: %d\n\r", id_IR, value_ir, id_IR_2nd, get_calibrated_prox(id_IR_2nd));
        } else {
            if (value_ir > MIN_VALUE_IR) {
            chprintf((BaseSequentialStream *)&SDU1, "id_min: %d  value: %d\n\r", id_IR, value_ir);
            chprintf((BaseSequentialStream *)&SDU1, "dvalue ir: %d\n\r", value_ir);
            chprintf((BaseSequentialStream *)&SDU1, "diatance in cm: %d\n\r", distance_mm(value_ir));
            }    
        }        
    #endif
    id_IR_2nd = -1;
    id_IR = 0;
    return distance_mm(value_ir);
}

float distance_mm(int value_ir){
    return 4e-6*((float)value_ir*(float)value_ir) -0.0205*(float)value_ir + 32.33;
}
