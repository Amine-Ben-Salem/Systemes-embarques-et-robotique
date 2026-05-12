#ifndef PI_REGULATOR_H
#define PI_REGULATOR_H

// Constants related to the PI regulator
#define ROTATION_THRESHOLD		10

#define ERROR_THRESHOLD			1.0f	//[mm] because of the noise of the IR sensor
#define KP						35.0f
#define KI 						2.0f	//must not be zero
#define MAX_SUM_ERROR 			(MOTOR_SPEED_LIMIT/KI)

//start the PI regulator thread
void pi_regulator_start(void);

//handle motors
void set_enabled_motors(bool enable);
void toggle_enabled_motors(void);
void recordStep(int16_t leftSpeed, int16_t rightSpeed);

#endif /* PI_REGULATOR_H */