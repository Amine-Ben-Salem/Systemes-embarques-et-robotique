#include <ch.h>
#include <hal.h>
#include <math.h>
#include <stdlib.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <sensors/proximity.h>
#include "proximity_proj.h"
#include "audio_proj.h"


//#define DEBUG_IR  // ENABLE DEBUGGING OUTPUTS, COMMENT THE DEFINE TO DISABLE

#define MIN_VALUE_IR 50 // MINIMUM VALUE FOR IR DETECTION, BELOW THIS VALUE THE DISTANCE IS CONSIDERED AS OUT OF RANGE
#define SUM_VALUE_IRS 100 // MINIMUM SUM OF THE TWO IR VALUES FOR THE 2ND IR DETECTION

#define LUT_SIZE 11 // LUT (LOOK UP TABLE) FOR IR VALUES AND CORRESPONDING DISTANCES IN MM

//RACHED'S DESK LUT
// static const int ir_vals[LUT_SIZE] = {3890, 3000, 1500, 600, 270, 150, 120, 90}; // BASED OF EXPERIMENTAL CALIBRATION,
// static const int dist_mm[LUT_SIZE] = {5,   10,   15,   20,  25,  30,  35,  40}; // THESE VALUES MAY VARY DEPENDING ON THE ENVIRONMENT AND THE ROBOT,
//                                                                                 //  THEY SHOULD BE ADJUSTED ACCORDINGLY

// //MED CLASSROOMS LUT
// static const int ir_vals[LUT_SIZE] = {3870,3800,3300,2500, 1100, 780, 510, 250, 131, 75, 30}; // BASED OF EXPERIMENTAL CALIBRATION,
// static const int dist_mm[LUT_SIZE] = {1   ,3   ,4   ,5   , 10  ,  12,  15,   20,  25, 30, 35}; // THESE VALUES MAY VARY DEPENDING ON THE ENVIRONMENT AND THE ROBOT,
    
//MED AMINE'S DESK LUT
static const int ir_vals[LUT_SIZE] = {3870,3700,1900, 820, 630, 360, 200, 110, 75, 30}; // BASED OF EXPERIMENTAL CALIBRATION,
static const int dist_mm[LUT_SIZE] = {1   ,3   ,5   , 10  ,  12,  15,   20,  25, 30, 35};  //  THEY SHOULD BE ADJUSTED ACCORDINGLY

static int8_t id_IR = -1;     // id by default = -1: No IR detected (object too far)
static int8_t id_IR_2nd = -1; // id by default = -1: No IR detected (object too far)

// Non shared functions proper to this source file

// Converts IR reading in mm using a LUT (LOOK UP TABLE) and linear interpolation, returns -1 if the value is out of range
float distance_mm(int ir) {
    // DETECTION RANGE
    if  (ir >= ir_vals[0]) return 0.0f; // TOO CLOSE, distance = 0 mm
    if  (ir <= MIN_VALUE_IR) return -1.0f; // TOO far, distance = -1 mm (out of range)

    float distance = -1.0f; // default value for out of range (TOO FAR)

    for (int i = 0; i < LUT_SIZE - 1; i++) {
        if (ir_vals[i] >= ir && ir >= ir_vals[i+1]) {

            float x1 = ir_vals[i];
            float x2 = ir_vals[i+1];
            float y1 = dist_mm[i];
            float y2 = dist_mm[i+1];

            // LINEAR INTERPOLATION
            distance = y1 + (ir - x1) * (y2 - y1) / (x2 - x1);
        }
    }

    return distance;
}

float get_IR_distance(void){
    // resets the ids
    id_IR = -1;
    id_IR_2nd = -1;
    //

    int value_ir = MIN_VALUE_IR;
    for (int i=0; i<PROXIMITY_NB_CHANNELS; i++) {
        if (get_calibrated_prox(i) >= value_ir) {
            id_IR = i;
            value_ir = get_calibrated_prox(id_IR);
        }
    }

    if (id_IR == 2 ){
        if ((get_calibrated_prox(1) > get_calibrated_prox(3)) && (get_calibrated_prox(1) + value_ir >= SUM_VALUE_IRS)) {
            id_IR_2nd = 1;
        } else if ((get_calibrated_prox(3) > get_calibrated_prox(1)) && (get_calibrated_prox(3) + value_ir >= SUM_VALUE_IRS)) {
            id_IR_2nd = 3;
        } else {
            id_IR = -1;
            value_ir = MIN_VALUE_IR; // to avoid having a value out of range for the distance calculation
        }
    }
    if (id_IR == 5 ){
        if ((get_calibrated_prox(4) > get_calibrated_prox(6)) && (get_calibrated_prox(4) + value_ir >= SUM_VALUE_IRS)) {
            id_IR_2nd = 4;
        } else if ((get_calibrated_prox(6) > get_calibrated_prox(4)) && (get_calibrated_prox(6) + value_ir >= SUM_VALUE_IRS)) {
            id_IR_2nd = 6;
        } else {
            id_IR = -1;
            value_ir = MIN_VALUE_IR; // to avoid having a value out of range for the distance calculation
        }
    }
    
    #ifdef DEBUG_IR
        chprintf((BaseSequentialStream *)&SDU1, "=====================proximity_proj.c=======================\n\r");
        chprintf((BaseSequentialStream *)&SDU1, "proximity proj: Enabled motors state  : %d \n\r", get_enabled_motors());
        if (id_IR_2nd != -1) {
            chprintf((BaseSequentialStream *)&SDU1, "id_min: %d , value_ir: %d , distance_mm: %.2f\n\r" 
                                            ,id_IR, get_calibrated_prox(id_IR), distance_mm(value_ir));
            chprintf((BaseSequentialStream *)&SDU1, "id_2nd: %d , value_ir: %d , distance_mm: %.2f\n\r" 
                                            ,id_IR_2nd, get_calibrated_prox(id_IR_2nd), distance_mm(get_calibrated_prox(id_IR_2nd)));
            chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");        
        } else {
            chprintf((BaseSequentialStream *)&SDU1, "id_min: %d , value_ ir: %d , distance_mm: %.2f\n\r" 
                                            ,id_IR, get_calibrated_prox(id_IR), distance_mm(value_ir));
            chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");  
        }        
    #endif
    return distance_mm(value_ir);
}

// getters for the id of the IR sensor with the minimum value and the second minimum value,
// used in the pi_regulator to determine the direction of the correction
int8_t get_id_IR(void) {
    return id_IR;
}

int8_t get_id_IR_2nd(void) {
    return id_IR_2nd;
}

