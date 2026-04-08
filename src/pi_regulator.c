#include <ch.h>
#include <hal.h>
#include <math.h>
#include <motors.h>
#include <stdlib.h>
#include "pi_regulator.h"
#include <usbcfg.h>
#include <chprintf.h>
#include "process_image.h"
#include <selector.h>

#define DEBUG_REGULATOR 0
#define KP_SPEED        8.0f
#define KP_ROTATION     0.5f
#define SPEED_DEADZONE  0.5f   // cm — en dessous, on ne bouge pas
#define ROT_DEADZONE    10     // pixels — correction de cap ignorée
#define MAX_SPEED       800    // steps/s

static bool enabled_motors = false;

static THD_WORKING_AREA(waPiRegulator, 256);
static THD_FUNCTION(PiRegulator, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    systime_t time;

    while(1){
        time = chVTGetSystemTime();

        float dist = get_distance_cm();
        // Ligne perdue → stop complet
        if(dist == 0.0f || !enabled_motors){
            right_motor_set_speed(0);
            left_motor_set_speed(0);
            chThdSleepUntilWindowed(time, time + MS2ST(10));
            continue;
        }

        // Erreur de distance
        float error = dist - GOAL_DISTANCE;
		// Facteur de vitesse selon le sélecteur
		float speed_factor = 1.0f;
		switch(get_selector()){
			case 0:  speed_factor = 0.25f; break;  // très lent
			case 1:  speed_factor = 0.50f; break;  // lent
			case 2:  speed_factor = 0.75f; break;  // moyen
			case 3:  speed_factor = 1.00f; break;  // normal
			default: speed_factor = 1.00f; break;
		}

	int16_t max_speed = (int16_t)(MAX_SPEED * speed_factor);

	// Erreur de distance — seulement si trop loin
	int16_t speed = 0;
	if(dist > GOAL_DISTANCE + SPEED_DEADZONE){
		speed = (int16_t)(KP_SPEED * (dist - GOAL_DISTANCE));
		if(speed > max_speed) speed = max_speed;
	}

	// Correction de cap
	int16_t correction = (int16_t)(get_line_position() - (IMAGE_BUFFER_SIZE / 2));
	if(abs(correction) < ROT_DEADZONE) correction = 0;

	int16_t left  = speed + (int16_t)(KP_ROTATION * correction);
	int16_t right = speed - (int16_t)(KP_ROTATION * correction);

	// speed toujours >= 0 donc on protège juste le cas positif
	if(left  < 0) left  = 0;
	if(right < 0) right = 0;


    right_motor_set_speed(MAX_SPEED + (int16_t)(KP_ROTATION * correction));
    left_motor_set_speed(MAX_SPEED - (int16_t)(KP_ROTATION * correction));
	#if DEBUG_REGULATOR
	chprintf((BaseSequentialStream *)&SDU1, "right: %d, left: %d\n",right, left);
	#endif
    chThdSleepUntilWindowed(time, time + MS2ST(10));
    }
}

void pi_regulator_start(void){
    chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO, PiRegulator, NULL);
}

void set_enabled_motors(bool enable){ enabled_motors = enable; }
void toogle_enabled_motors(void){ enabled_motors = !enabled_motors; }