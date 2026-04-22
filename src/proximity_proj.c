#include <sensors/proximity.h>
#include <ch.h>
#include <hal.h>
#include <math.h>
#include <stdlib.h>
#include <usbcfg.h>
#include <chprintf.h>
#include "proximity_proj.h"

#define MIN_VALUE_IR 30 // MINIMUM VALUE FOR IR DETECTION, BELOW THIS VALUE THE DISTANCE IS CONSIDERED AS OUT OF RANGE
#define DEBUG_IR 1 // SET TO 1 TO ENABLE DEBUGGING OUTPUTS, 0 TO DISABLE
#define LUT_SIZE 8 // LUT (LOOK UP TABLE) FOR IR VALUES AND CORRESPONDING DISTANCES IN MM

static const int ir_vals[LUT_SIZE] = {3900, 3000, 1500, 600, 270, 150, 120, 90}; // BASED OF EXPERIMENTAL CALIBRATION,
static const int dist_mm[LUT_SIZE] = {5,   10,   15,   20,  25,  30,  35,  40}; // THESE VALUES MAY VARY DEPENDING ON THE ENVIRONMENT AND THE ROBOT,
                                                                                //  THEY SHOULD BE ADJUSTED ACCORDINGLY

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
            chprintf((BaseSequentialStream *)&SDU1, "distance in mm: %.2f\n\r", distance_mm(value_ir));
            }    
        }        
    #endif
    id_IR_2nd = -1;
    id_IR = 0;
    return distance_mm(value_ir);
}

float distance_mm(int ir) {

    // DETECTION RANGE
    if (ir >= ir_vals[0] || ir <= ir_vals[LUT_SIZE-1]) return -1.0F;

    for (int i = 0; i < LUT_SIZE - 1; i++) {
        if (ir_vals[i] >= ir && ir >= ir_vals[i+1]) {

            float x1 = ir_vals[i];
            float x2 = ir_vals[i+1];
            float y1 = dist_mm[i];
            float y2 = dist_mm[i+1];

            // LINEAR INTERPOLATION
            return y1 + (ir - x1) * (y2 - y1) / (x2 - x1);
        }
    }

    return 0; 
}

