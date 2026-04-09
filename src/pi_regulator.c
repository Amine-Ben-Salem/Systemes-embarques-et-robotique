#include <ch.h>
#include <hal.h>
#include <math.h>
#include <motors.h>
#include <stdlib.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <selector.h>
#include "pi_regulator.h"
#include "process_image.h"

#define DEBUG_REGULATOR 1

#define KP_SPEED      8.0f
#define KP_ROTATION   0.5f
#define SPEED_DEADZONE 0.5f   // cm  — en dessous on ne bouge pas
#define ROT_DEADZONE  10      // px  — correction de cap ignorée
#define MAX_SPEED     800     // steps/s

// Facteurs de vitesse selon la position du sélecteur (0–3)
static const float speed_factors[4] = { 0.25f, 0.50f, 0.75f, 1.00f };

static bool enabled_motors = false;

static THD_WORKING_AREA(waPiRegulator, 256);
static THD_FUNCTION(PiRegulator, arg) {
    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    while (1) {
        systime_t time = chVTGetSystemTime();

        float dist = get_distance_cm();

        // Ligne perdue ou moteurs désactivés → arrêt
        if (dist == 0.0f || !enabled_motors) {
            right_motor_set_speed(0);
            left_motor_set_speed(0);
            chThdSleepUntilWindowed(time, time + MS2ST(10));
            continue;
        }

        // Vitesse max modulée par le sélecteur
        uint8_t sel = get_selector();
        float   factor    = (sel < 4) ? speed_factors[sel] : 1.0f;
        int16_t max_speed = (int16_t)(MAX_SPEED * factor);

        // Vitesse de rapprochement (seulement si trop loin)
        int16_t speed = 0;
        if (dist > GOAL_DISTANCE + SPEED_DEADZONE) {
            speed = (int16_t)(KP_SPEED * (dist - GOAL_DISTANCE));
			if (speed < 400) speed = 400;
            if (speed > max_speed) speed = max_speed;
        }

        // Correction latérale
        int16_t correction = (int16_t)(get_line_position() - IMAGE_BUFFER_SIZE / 2);
        if (abs(correction) < ROT_DEADZONE) correction = 0;

        int16_t left  = speed + (int16_t)(KP_ROTATION * correction);
        int16_t right = speed - (int16_t)(KP_ROTATION * correction);

        if (left  < 0) left  = 0;
        if (right < 0) right = 0;

        left_motor_set_speed(left);
        right_motor_set_speed(right);

        #if DEBUG_REGULATOR
        chprintf((BaseSequentialStream *)&SDU1, "L=%d R=%d dist=%.1f\n", left, right, dist);
        #endif

        chThdSleepUntilWindowed(time, time + MS2ST(10));
    }
}

void pi_regulator_start(void) {
    chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO, PiRegulator, NULL);
}

void set_enabled_motors(bool enable)  { enabled_motors = enable; }
void toogle_enabled_motors(void)      { enabled_motors = !enabled_motors; }