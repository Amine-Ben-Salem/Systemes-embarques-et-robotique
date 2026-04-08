#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <stdlib.h>
#include <selector.h>
 
#include "pi_regulator.h"
#include "process_image.h"
 
static bool enabled_motors = false;
 
//simple PI regulator implementation
int16_t pi_regulator(float distance, float goal){
 
	float error = 0;
	float speed = 0;
 
	static float sum_error = 0;
 
	error = distance - goal;
 
	//disables the PI regulator if the error is too small
	if(fabs(error) < ERROR_THRESHOLD){
		return 0;
	}
 
	sum_error += error;
 
	if(sum_error > MAX_SUM_ERROR){
		sum_error = MAX_SUM_ERROR;
	}else if(sum_error < -MAX_SUM_ERROR){
		sum_error = -MAX_SUM_ERROR;
	}
 
	speed = KP * error + KI * sum_error;
 
    return (int16_t)speed;
}
 
static THD_WORKING_AREA(waPiRegulator, 256);
static THD_FUNCTION(PiRegulator, arg) {
 
    chRegSetThreadName(__FUNCTION__);
    (void)arg;
 
    systime_t time;
 
    int16_t speed = 0;
    int16_t speed_correction = 0;
 
    while(1){
        time = chVTGetSystemTime();
 
        // Si pas de ligne détectée, on arrête tout
        if(get_distance_cm() == 0.0f){
            right_motor_set_speed(0);
            left_motor_set_speed(0);
            chThdSleepUntilWindowed(time, time + MS2ST(10));
        }
 
        speed = pi_regulator(get_distance_cm(), GOAL_DISTANCE);
 
        // Coefficient de vitesse selon la position du selector (0 à 15)
        switch(get_selector()){
            case 0:
            case 1:
            case 2:
            case 3:  speed = (int16_t)(speed * 0.5f);  break; // lent
            case 4:
            case 5:
            case 6:
            case 7:  speed = (int16_t)(speed * 0.75f); break; // moyen-lent
            case 8:
            case 9:
            case 10:
            case 11:                                    break; // normal x1
            case 12:
            case 13:
            case 14:
            case 15: speed = (int16_t)(speed * 1.5f);  break; // rapide
            default:                                    break;
        }
 
        speed_correction = (get_line_position() - (IMAGE_BUFFER_SIZE/2));
 
        if(abs(speed_correction) < ROTATION_THRESHOLD){
        	speed_correction = 0;
        }
 
		if(enabled_motors){
			right_motor_set_speed(speed - ROTATION_COEFF * speed_correction);
			left_motor_set_speed(speed + ROTATION_COEFF * speed_correction);
		} else {
			right_motor_set_speed(0);
			left_motor_set_speed(0);
		}
 
        chThdSleepUntilWindowed(time, time + MS2ST(10));
    }
}
 
void pi_regulator_start(void) {
	chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO, PiRegulator, NULL);
}
 
void set_enabled_motors(bool enable) {
	enabled_motors = enable;
}
 
void toogle_enabled_motors() {
	enabled_motors = !enabled_motors;
}