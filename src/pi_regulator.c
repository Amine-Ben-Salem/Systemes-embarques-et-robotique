#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <stdlib.h>
#include <audio/play_melody.h>


#include "pi_regulator.h"
#include "proximity_proj.h"
#include "audio_proj.h"
#include "melody_proj.h"

#define DEBUG_PI_REGULATOR // comment to disable

#define GOAL_DISTANCE 35.0f // in mm !

#define MAX_STEPS 100

<<<<<<< HEAD
static int16_t leftBuffer[MAX_STEPS];
static int16_t rightBuffer[MAX_STEPS];
static mutex_t buffer_mutex;
=======
static int16_t leftBuffer[MAX_STEPS]  = {0};
static int16_t rightBuffer[MAX_STEPS] = {0};

>>>>>>> origin/MiniProj(R)
static uint16_t index = 0; //INDEX OF THE RECORD STEPS BUFFERS
//static uint16_t index_inv = 0; //INDEX OF THE RECORD STEPS BUFFERS INVERSED

static bool error_detection = false; // set to true if we detect an error in the IR sensor readings, 
//for example if IR3 is the closest but neither IR2 nor IR4 are detected, 
//which should not happen in normal conditions and may indicate a problem with the sensors or the environment. 
//This variable can be used to trigger an alert or a specific behavior in the robot when such an error is detected.

// local global variables in pi_regulator.c
static int16_t speed_correction = 1;
static int8_t speed_sign = 1;  // whether to  go forward (+1) or backward (-1), can be later changed depending on closest IR sensor
static int8_t rot_sign_right = 1;
static int8_t rot_sign_left = 1;

//simple PI regulator implementation
int16_t pi_regulator(float distance, float goal){

	float error = 0;
	float speed = 0;

	static float sum_error = 0;

    //================================
    // ADDED THIS CONDITION
    // Handles the case when there's no object detected or too far

    #ifdef DEBUG_PI_REGULATOR
        chprintf((BaseSequentialStream *)&SDU1, "Distance in fct pi_regulator: %.2f\n\r", distance);
    #endif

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
    #ifdef DEBUG_PI_REGULATOR
        chprintf((BaseSequentialStream *)&SDU1, "Distance: %.2f, Goal: %.2f, Error: %.2f, Sum Error: %.2f\n\r", distance, goal, error, sum_error);
        chprintf((BaseSequentialStream *)&SDU1, "KP: %.2f, KI: %.2f, Speed: %.2f\n\r", KP, KI, speed);
    #endif
    return (int16_t)speed;
}

void do_correction(int8_t id_IR, int8_t id_IR_2nd) {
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
    if (id_IR == 0) {  // IR1 REVERSE
        rot_sign_right = 1;
        rot_sign_left = -1;
        speed_sign = -1;
        speed_correction = 110;
    }

    if (id_IR == 1) { // IR2 REVERSE
        rot_sign_right = 1;
        rot_sign_left = -1;
        speed_sign = -1;
        speed_correction = 200;
    }
    
    if (id_IR == 7) { // IR8 REVERSE
        rot_sign_right = -1;
        rot_sign_left = 1;
        speed_sign = -1;
        speed_correction = 110;
    }

    if (id_IR == 6) { // IR7 REVERSE
        rot_sign_right = -1;
        rot_sign_left = 1;
        speed_sign = -1;
        speed_correction = 200;
    }

    if (id_IR == 3) { // IR4 FORWARD
        rot_sign_right = 1;
        rot_sign_left = -1;
        speed_sign = 1;
        speed_correction = 150;
    }

    if (id_IR == 4) { // IR5 FORWARD
        rot_sign_right = -1;
        rot_sign_left  =  1;
        speed_sign = 1;
        speed_correction = 150;
    }

    if (id_IR == 2) { // IR3 SPECIAL
        if (id_IR_2nd == 1) { // IR2 REVERSE
            rot_sign_right = 1;
            rot_sign_left = -1;
            speed_sign = -1;
            speed_correction = 350; // to turn more
        }
        else if (id_IR_2nd == 3) { // IR4 FORWARD
            rot_sign_right = 1;
            rot_sign_left = -1;
            speed_sign = 1;
            speed_correction = 350; // to turn more
        }
    }
    if (id_IR == 5) { // IR6 SPECIAL
        if (id_IR_2nd == 4) { // IR5 FORWARD
            rot_sign_right = -1;
            rot_sign_left = 1;
            speed_sign = 1;
            speed_correction = 350; // to turn more
        }
        else if (id_IR_2nd == 6) { // IR7 REVERSE
            rot_sign_right = -1;
            rot_sign_left = 1;
            speed_sign = -1;
            speed_correction = 350; // to turn more
        }
    }
    return;
} 

static THD_WORKING_AREA(waPiRegulator, 4096);
static THD_FUNCTION(PiRegulator, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;
    chMtxObjectInit(&buffer_mutex);
    systime_t time;
    static int16_t speed = 0;
    static int16_t speed_right = 0;
    static int16_t speed_left = 0;    

    while(1){
        
        time = chVTGetSystemTime();
        
        //computes the speed to give to the motors
        //get_IR_distance() is modified by proximity;c
        uint8_t enabled_motors = get_enabled_motors();
		if (enabled_motors) {
            speed = pi_regulator(get_IR_distance(), GOAL_DISTANCE);
            #ifdef DEBUG_PI_REGULATOR
                chprintf((BaseSequentialStream *)&SDU1, "===================thread: pi_regulator===================\n\r");
                chprintf((BaseSequentialStream *)&SDU1, "Speed after pi_regulator: %d step/s\n\r", speed);
                chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");
            #endif
            // if the speed is not zero, we need to check the IR sensors to command accordingly the motors to turn and correct the trajectory of the robot
            #ifdef DEBUG_PI_REGULATOR
                chprintf((BaseSequentialStream *)&SDU1, "Enabled motors state  : %d, error_detection : %d\n\r", enabled_motors,error_detection);
                chprintf((BaseSequentialStream *)&SDU1, "Index record: %d \n\r", index);
                chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");
            #endif
            
            if (!error_detection && (speed != 0)) {
                do_correction(get_id_IR(), get_id_IR_2nd());
                //applies the speed from the PI regulator and the correction for the rotation (no error in readings)
                speed_right = speed_sign*( speed + rot_sign_right  * speed_correction);
                speed_left  = speed_sign*( speed + rot_sign_left   * speed_correction);
                #ifdef DEBUG_PI_REGULATOR
                    chprintf((BaseSequentialStream *)&SDU1, "====================thread: pi_regulator=======================\n\r");
                    chprintf((BaseSequentialStream *)&SDU1, "Speed from regulation : %d step/s\n\r", speed);
                    chprintf((BaseSequentialStream *)&SDU1, "Speed right: %d step/s, Speed left: %d step/s\n\r", speed_right, speed_left);
                    chprintf((BaseSequentialStream *)&SDU1, "Index record: %d\n\r", index);
                    chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");
                #endif
                //playMelody(EXTERNAL_SONG, ML_WAIT_AND_CHANGE, &ALARM_MELODY);
                right_motor_set_speed(speed_right);
                left_motor_set_speed(speed_left);
<<<<<<< HEAD
                chMtxLock(&buffer_mutex);
                recordStep(speed_left, speed_right);
                chMtxUnlock(&buffer_mutex);
            }
		}
		else {
            stopCurrentMelody(); // STOP THE MELODY
            index_inv = index; // to inverse the record of the steps for the backward movement
            index = 0; // reset the index for the next forward movement
            chMtxLock(&buffer_mutex);
            chSysLock();
            while (index_inv > 0) {
                right_motor_set_speed(-rightBuffer[index_inv]);
                left_motor_set_speed(-leftBuffer[index_inv]);
                index_inv--;
            }
            set_enabled_motors(true); // we set the motors to enabled for the next forward movement, but they will be stopped immediately in the next loop iteration if the speed is zero
            chSysUnlock();
            chMtxUnlock(&buffer_mutex);		
            }

=======
                recordStep(speed_left,speed_right);
            } else {
                right_motor_set_speed(0);
                left_motor_set_speed(0);
            }
		}
		else {
            #ifdef DEBUG_PI_REGULATOR
                chprintf((BaseSequentialStream *)&SDU1, "====================thread: pi_regulator=======================\n\r");
                chprintf((BaseSequentialStream *)&SDU1, "MOTOR DISABLED, DO REVERSE \n\r");
                chprintf((BaseSequentialStream *)&SDU1, "Index: %d\n\r", index);
                chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");
            #endif
            if (index > 0) {
                right_motor_set_speed(-rightBuffer[index]);
                left_motor_set_speed(-leftBuffer[index]);
                index--;
            } else {
                right_motor_set_speed(0);
                left_motor_set_speed(0);
            }
        }
>>>>>>> origin/MiniProj(R)
        // resets the variables for the next iteration
        speed_correction = 1;
        speed_sign = 1;  // whether to  go forward (+1) or backward (-1), can be later changed depending on closest IR sensor
        rot_sign_right = 1;
        rot_sign_left = 1;
        //10Hz PI regulator frequency (approximately of course)
        chThdSleepUntilWindowed(time, time + MS2ST(100));
    }
}


// function to be called in main.c when wanting to instantiate the pi regulator thread
void pi_regulator_start(void) {
	chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO+1, PiRegulator, NULL);
}


// function to be called in main.c when the "user button" is pressed to toggle the state of the motors (later sound)
// void toggle_enabled_motors() {
// 	enabled_motors = !enabled_motors;
// }


void recordStep(int16_t leftSpeed, int16_t rightSpeed) {
    if (index < MAX_STEPS) {
        leftBuffer[index] = leftSpeed;
        rightBuffer[index] = rightSpeed;
        index++;
    }
    else {
        index = 0; // reset the index if we exceed the max steps, we will overwrite the previous steps but it is not a problem as we will not use them anymore
    }
}

