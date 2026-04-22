#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <stdlib.h>

#include "pi_regulator.h"
//#include "proximity_proj.h" // contient GOAL DISTANCE
#define GOAL_DISTANCE 	2.0f 

static bool enabled_motors = false;

//simple PI regulator implementation
int16_t pi_regulator(float distance, float goal){

	float error = 0;
	float speed = 0;

	static float sum_error = 0;

    //================================
    // ADDED THIS CONDITION
    // Handles the case when there's no object detected
    if (distance < 0) { 
        sum_error = 0; // for anti-windup, we reset the sum of the error when we are in the "no object" case
        return 0; // Stop the motors
    }

    // ===============================


	error = goal - distance; // Inverted the error sign here so that the robot moves away from the goal !

	//disables the PI regulator if the error is to small
	//this avoids to always move as we cannot exactly be where we want and 
	//the IR sensors are noisy
	if(fabs(error) < ERROR_THRESHOLD){
        sum_error = 0; // for anti-windup, we reset the sum of the error when we are close enough to the goal
		return 0;
	}

	sum_error += error;

	//we set a maximum and a minimum for the sum to avoid an uncontrolled growth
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
    int16_t speed_correction = 10;
    int8_t speed_sign = 1;  // whether to  go forward (+1) or backward (-1), can be later changed depending on closest IR sensor
    int8_t rot_sign_right = 1;
    int8_t rot_sign_left = 1;
    

    while(1){
        
        //time = chVTGetSystemTime();
        
        //computes the speed to give to the motors
        //distance_cm is modified by the proximity sensor thread
        speed = pi_regulator(get_distance_cm(), GOAL_DISTANCE);

        // if the speed is not zero, we need to check the IR sensors to command accordingly the motors to turn and correct the trajectory of the robot
		if (enabled_motors & (speed != 0)){
            do_correction(get_id_IR(), get_id_IR_2nd(), &speed_sign, &rot_sign_right, 
                          &rot_sign_left, &speed_correction);
			//applies the speed from the PI regulator and the correction for the rotation
			right_motor_set_speed(speed_sign*( speed + rot_sign_right * ROTATION_COEFF * speed_correction));
			left_motor_set_speed(speed_sign*( speed + rot_sign_left * ROTATION_COEFF * speed_correction));
		}
		else {
			//stop the motors
			right_motor_set_speed(0);
			left_motor_set_speed(0);
		}

        //100Hz PI regulator frequency (approximately of course)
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

void do_correction(int8_t id_IR, int8_t id_IR_2nd, int8_t *speed_sign, int8_t *rot_sign_right, 
                   int8_t *rot_sign_left, int16_t *speed_correction) {
    /*
                           BACK
                        *********   
                 IR4 ***         *** IR5
                    ***           ***
                   **               **
                  **                 **
        RIGHT IR3 **                 ** IR6 LEFT
                  **                 **
                   **               **
                    ***           ***
                 IR2 ***         *** IR7
                        ********* 
                        IR1    IR8
                           FRONT
    */
    if (id_IR == 0 || id_IR == 1) {  // IR1 and IR2 REVERSE
        rot_sign_right = 1;
        rot_sign_left = -1;
        speed_sign = -1;
    }
    if (id_IR == 3 || id_IR == 4) { // IR4 and IR5 FORWARD
        rot_sign_right = 1;
        rot_sign_left = 1;
        speed_sign = 1;
    }
    if (id_IR == 2) { // IR3 SPECIAL
        if (id_IR_2nd == 1) { // IR2 REVERSE
            rot_sign_right = 1;
            rot_sign_left = -1;
            speed_sign = -1;
            speed_correction = 20; // to turn more
        }
        else if (id_IR_2nd == 3) { // IR4 FORWARD
            rot_sign_right = 1;
            rot_sign_left = -1;
            speed_sign = 1;
            speed_correction = 20; // to turn more
        }
    }
    if (id_IR == 5) { // IR6 SPECIAL
        if (id_IR_2nd == 7) { // IR8 REVERSE
            rot_sign_right = -1;
            rot_sign_left = 1;
            speed_sign = -1;
            speed_correction = 20; // to turn more
        }
        else if (id_IR_2nd == 6) { // IR7 FORWARD
            rot_sign_right = 1;
            rot_sign_left = -1;
            speed_sign = 1;
            speed_correction = 20; // to turn more
        }
    }
} 

uint8_t get_id_IR() {
    return 0;
}