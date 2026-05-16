#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <stdlib.h>
#include <audio/play_melody.h>
#include <leds.h>


#include "pi_regulator.h"
#include "proximity_proj.h"
#include "audio_proj.h"
#include "melody_proj.h"

//#define DEBUG_PI_REGULATOR // ENABLE DEBUGGING OUTPUTS, COMMENT THE DEFINE TO DISABLE

#define GOAL_DISTANCE 35.0f // in mm !

// Defines used for turning corrections applied to the motors right & left
#define SPEED_CORRECTION_0 100 //IR1 & IR8
#define SPEED_CORRECTION_1 150 //IR4 & IR5
#define SPEED_CORRECTION_2 250 //IR2 & IR7
#define SPEED_CORRECTION_3 350 //IR3 & IR6

// Defines the size of the array that contains the stored steps for the wayback when first entering the STOP mode
#define MAX_STEPS 11000

// Definition of the record step buffers accessed during the wayback
static int16_t leftBuffer[MAX_STEPS]  = {0};
static int16_t rightBuffer[MAX_STEPS] = {0};

static uint16_t index = 0; //INDEX OF THE RECORD STEPS BUFFERS

// local global variables in pi_regulator.c
static int16_t speed_correction = 0;
static int8_t speed_sign = 0;  // whether to  go forward (+1) or backward (-1), can be later changed depending on closest IR sensor
static int8_t rot_sign_right = 1;
static int8_t rot_sign_left = 1;

//simple PI regulator implementation
int16_t pi_regulator(float distance, float goal){

	float error = 0;
	float speed = 0;

	static float sum_error = 0;

    #ifdef DEBUG_PI_REGULATOR
        chprintf((BaseSequentialStream *)&SDU1, "Distance in fct pi_regulator: %.2f\n\r", distance);
    #endif

    // Handles the case when there's no object detected (too far)
    if (distance < 0) { 
        sum_error = 0; // for anti-windup, we reset the sum of the error when we are in the "no object" case
        return 0; // Stop the motors
    }

	error = goal - distance; // Inverted the error sign here so that the robot moves away from the goal !
    
	// disables the PI regulator if the error is to small
	// this avoids to always move as we cannot exactly be where we want and 
	// the IR sensors are noisy
	if(fabs(error) < ERROR_THRESHOLD){
        sum_error = 0; // for anti-windup, we reset the sum of the error when we are close enough to the goal
		return 0; // Stop the motors
	}

	sum_error += error;
    
	// We set a maximum and a minimum for the sum to avoid an uncontrolled growth
	if(sum_error > MAX_SUM_ERROR){
		sum_error = MAX_SUM_ERROR;
	}else if(sum_error < -MAX_SUM_ERROR){
		sum_error = -MAX_SUM_ERROR;
	}

	speed = KP * error + KI * sum_error;

    // We can't surpass the speed limit, so we set it at that even though it's done automatically by the epuck library (good for debugging later)
    if (speed > MOTOR_SPEED_LIMIT) {
        speed = MOTOR_SPEED_LIMIT;
    } else if (speed < -MOTOR_SPEED_LIMIT) {
        speed = -MOTOR_SPEED_LIMIT;
    }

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

    switch (id_IR) {

        // ================= FRONT SENSORS =================
        
        case 0: // IR1 REVERSE
            rot_sign_right = 1;
            rot_sign_left  = -1;
            speed_sign     = -1;
            speed_correction = SPEED_CORRECTION_0;
            break;

        case 1: // IR2 REVERSE
            rot_sign_right = 1;
            rot_sign_left  = -1;
            speed_sign     = -1;
            speed_correction = SPEED_CORRECTION_2;
            break;

        case 7: // IR8 REVERSE
            rot_sign_right = -1;
            rot_sign_left  = 1;
            speed_sign     = -1;
            speed_correction = SPEED_CORRECTION_0;
            break;

        case 6: // IR7 REVERSE
            rot_sign_right = -1;
            rot_sign_left  = 1;
            speed_sign     = -1;
            speed_correction = SPEED_CORRECTION_2;
            break;

        // ================= BACK SENSORS =================

        case 3: // IR4 FORWARD
            rot_sign_right = 1;
            rot_sign_left  = -1;
            speed_sign     = 1;
            speed_correction = SPEED_CORRECTION_1;
            break;

        case 4: // IR5 FORWARD
            rot_sign_right = -1;
            rot_sign_left  = 1;
            speed_sign     = 1;
            speed_correction = SPEED_CORRECTION_1;
            break;

        // ================= LATERAL SPECIAL CASES =================

        case 2: // IR3 SPECIAL

            switch (id_IR_2nd) {

                case 1: // IR2 REVERSE
                    rot_sign_right = 1;
                    rot_sign_left  = -1;
                    speed_sign     = -1;
                    speed_correction = SPEED_CORRECTION_3;
                    break;

                case 3: // IR4 FORWARD
                    rot_sign_right = 1;
                    rot_sign_left  = -1;
                    speed_sign     = 1;
                    speed_correction = SPEED_CORRECTION_3;
                    break;

                default:
                    break;
            }
            break;

        case 5: // IR6 SPECIAL

            switch (id_IR_2nd) {

                case 4: // IR5 FORWARD
                    rot_sign_right = -1;
                    rot_sign_left  = 1;
                    speed_sign     = 1;
                    speed_correction = SPEED_CORRECTION_3;
                    break;

                case 6: // IR7 REVERSE
                    rot_sign_right = -1;
                    rot_sign_left  = 1;
                    speed_sign     = -1;
                    speed_correction = SPEED_CORRECTION_3;
                    break;

                default:
                    break;
            }
            break;
        default:
            break;
    }
    return;
}

static THD_WORKING_AREA(waPiRegulator, 1024);
static THD_FUNCTION(PiRegulator, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;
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
                chprintf((BaseSequentialStream *)&SDU1, "Enabled motors state  : %d\n\r", enabled_motors);
                chprintf((BaseSequentialStream *)&SDU1, "Index record: %d \n\r", index);
                chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");
            #endif
            
            if (speed != 0) {
                do_correction(get_id_IR(), get_id_IR_2nd());
                //applies the speed from the PI regulator and the correction for the rotation
                speed_right = speed_sign * (speed + rot_sign_right  * speed_correction);
                speed_left  = speed_sign * (speed + rot_sign_left   * speed_correction);
                if (speed_right > MOTOR_SPEED_LIMIT) {
                    speed_right = MOTOR_SPEED_LIMIT;
                } else if (speed_right < -MOTOR_SPEED_LIMIT) {
                    speed_right = -MOTOR_SPEED_LIMIT;
                }
                if (speed_left > MOTOR_SPEED_LIMIT) {
                    speed_left = MOTOR_SPEED_LIMIT;
                } else if (speed_left < -MOTOR_SPEED_LIMIT) {
                    speed_left = -MOTOR_SPEED_LIMIT;
                }
                #ifdef DEBUG_PI_REGULATOR
                    chprintf((BaseSequentialStream *)&SDU1, "====================thread: pi_regulator=======================\n\r");
                    chprintf((BaseSequentialStream *)&SDU1, "Speed from regulation : %d step/s\n\r", speed);
                    chprintf((BaseSequentialStream *)&SDU1, "Speed right: %d step/s, Speed left: %d step/s\n\r", speed_right, speed_left);
                    chprintf((BaseSequentialStream *)&SDU1, "Index record: %d\n\r", index);
                    chprintf((BaseSequentialStream *)&SDU1, "==============================================================\n\r");
                #endif
                right_motor_set_speed(speed_right);
                left_motor_set_speed(speed_left);
                playMelody(EXTERNAL_SONG, ML_SIMPLE_PLAY, &RUN_MELODY);
                recordStep(speed_left,speed_right);
            } else {
                stopCurrentMelody();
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
                playMelody(EXTERNAL_SONG, ML_SIMPLE_PLAY, &WAYBACK_MELODY);
                right_motor_set_speed(-rightBuffer[index]);
                left_motor_set_speed(-leftBuffer[index]);
                index--;
            } else {
                stopCurrentMelody();
                right_motor_set_speed(0);
                left_motor_set_speed(0);
            }
        }
        // resets the variables for the next iteration
        speed_correction = 0;
        speed_sign = 0;  // whether to  go forward (+1) or backward (-1), can be later changed depending on closest IR sensor
        rot_sign_right = 1;
        rot_sign_left = 1;
        //PI regulator thread frequency
        #ifdef DEBUG_PI_REGULATOR
            chprintf((BaseSequentialStream *)&SDU1, "PI regulator time = %d\n", chVTGetSystemTime()-time);
        #endif
        chThdSleepUntilWindowed(time, time + MS2ST(50));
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

