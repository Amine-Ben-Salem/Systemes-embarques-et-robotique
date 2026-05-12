#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <audio/microphone.h>
#include <arm_math.h>
#include <leds.h>

#include "audio_proj.h"
#include "main.h"
#include "fft.h"

//#define DEBUG_AUDIO  // ENABLE DEBUGGING OUTPUTS, COMMENT THE DEFINE TO DISABLE

#define compteur_threshold_min 4 // minimum number of consecutive detections of the target frequency range before considering it as a valid command, to avoid false positives from noise or other frequencies
#define compteur_threshold_max 11 // number of consecutive detections of the target frequency range before actually toggling the motors state, to avoid false positives from noise or other frequencies

//static mutex_t bufferMtx;

//2 times FFT_SIZE because these arrays contain complex numbers (real + imaginary)
static float micLeft_cmplx_input[2 * FFT_SIZE];
static float micRight_cmplx_input[2 * FFT_SIZE];
static float micFront_cmplx_input[2 * FFT_SIZE];
static float micBack_cmplx_input[2 * FFT_SIZE];
//Arrays containing the computed magnitude of the complex numbers
static float micLeft_output[FFT_SIZE];
static float micRight_output[FFT_SIZE];
static float micFront_output[FFT_SIZE];
static float micBack_output[FFT_SIZE];

static uint8_t enabled_motors = 0;
 
#define MIN_VALUE_THRESHOLD 10000.0f
#define FREQ_STOP_L  128 // 126.5*15.625 = 1976.5625Hz
#define FREQ_STOP_H  132 // 130.5*15.625 = 2039.0625Hz
#define FREQ_RUN_L   95.5 // 94.5*15.625 = 1476.5625Hz
#define FREQ_RUN_H   100 // 98.5*15.625 = 1539.0625Hz
#define MAX_FREQ   200
#define MIN_FREQ   15


/*
*	Simple function used to detect the highest value in a buffer
*	and to execute a motor command depending on it
*/

// function to toggle all the LEDs around the robot, used for visual feedback when we detect the target frequency ranges for the sound remote control
void toggle_all_leds(color_led_name_t rgb_color, uint8_t intensity) {
	// RED LEDs
	set_led(LED1,2); 
	set_led(LED3,2); 
	set_led(LED5,2); 
	set_led(LED7,2); 
	// RGB LEDs
	toggle_rgb_led(LED2, rgb_color, intensity); 
	toggle_rgb_led(LED4, rgb_color, intensity); 
	toggle_rgb_led(LED6, rgb_color, intensity); 
	toggle_rgb_led(LED8, rgb_color, intensity); 
}

void sound_remote(float* data){
	float max_norm = MIN_VALUE_THRESHOLD;
	int16_t max_norm_index = -1; 
	static uint8_t compteur = 0;
	static uint8_t compteur_max_reached = 0; // only serves for debugging to determine the min threshold for detection

	//search for the highest peak
	for(uint16_t i = MIN_FREQ ; i <= MAX_FREQ ; i++){
		if(data[i] > max_norm){
			max_norm = data[i];
			max_norm_index = i;
		}
	}
	//RUN
	if(max_norm_index >= FREQ_RUN_L && max_norm_index <= FREQ_RUN_H){
		if (enabled_motors) {
			return; // already in run mode, no need to change anything
		}
		compteur++;
		if (compteur > compteur_max_reached) {
			compteur_max_reached = compteur;
		}
		if (compteur > compteur_threshold_min) {
			set_body_led(0); // turns off the body LED when the motors are on
			// toggle both RGB LEDs & RED LEDs
			toggle_all_leds(BLUE_LED, RGB_MAX_INTENSITY/2); 
		}
		if (compteur > compteur_threshold_max) {
			set_front_led(1); // turns on the front LED when the counter hits the threshold value (not from noise !)
			enabled_motors = 1; // enable the motors (run mode)
			compteur = 0;
			compteur_max_reached = 0;
		}
    } 
	//STOP
	else if (max_norm_index >= FREQ_STOP_L && max_norm_index <= FREQ_STOP_H) {
		if (!enabled_motors) {
			return; // already in stop mode, no need to change anything
		}
		compteur++;
		if (compteur > compteur_max_reached) {
			compteur_max_reached = compteur;
		}
		if (compteur > compteur_threshold_min) {
			set_front_led(0); // turns on the front LED when the motors are off
			// toggle both RGB LEDs & RED LEDs
			toggle_all_leds(BLUE_LED, RGB_MAX_INTENSITY/2); 
		}
		if (compteur > compteur_threshold_max) {
			set_body_led(1); // turns on the body LED when the counter hits the threshold value (not from noise !)
			enabled_motors = 0; // disable the motors (stop mode)
			compteur = 0;
			compteur_max_reached = 0;
		}
	} else {
		// by default reset the counter for the frequency detection range when we may have false positives from noise or other frequencies
		compteur = 0;
	}
	#ifdef DEBUG_AUDIO
    		float freq = max_norm_index * 15.625f;
			chprintf((BaseSequentialStream *)&SDU1,"--------------------audio_proj.c---------------------\r\n");
			chprintf((BaseSequentialStream *)&SDU1,"Freq=%.2f Hz, compteur= %d, compteur_max_reached= %d\r\n",freq,compteur,compteur_max_reached);
			chprintf((BaseSequentialStream *)&SDU1,"Enable motors = %d  \r\n",enabled_motors);
			chprintf((BaseSequentialStream *)&SDU1,"Max Norme = %2.f, Max Norme Index = %d  \r\n",max_norm, max_norm_index);
			chprintf((BaseSequentialStream *)&SDU1,"-----------------------------------------------------\r\n");
	#endif
}
/*
*	Callback called when the demodulation of the four microphones is done.
*	We get 160 samples per mic every 10ms (16kHz)
*	
*	params :
*	int16_t *data			Buffer containing 4 times 160 samples. the samples are sorted by micro
*							so we have [micRight1, micLeft1, micBack1, micFront1, micRight2, etc...]
*	uint16_t num_samples	Tells how many data we get in total (should always be 640)
*/
void processAudioData(uint16_t *data, uint16_t num_samples){

	/*
	*
	*	We get 160 samples per mic every 10ms
	*	So we fill the samples buffers to reach
	*	1024 samples, then we compute the FFTs.
	*
	*/

	static uint16_t nb_samples = 0;

	//loop to fill the buffers
	for(uint16_t i = 0 ; i < num_samples ; i+=4){
		//construct an array of complex numbers. Put 0 to the imaginary part
		micRight_cmplx_input[nb_samples] = (float)data[i + MIC_RIGHT];
		micLeft_cmplx_input[nb_samples] = (float)data[i + MIC_LEFT];
		micBack_cmplx_input[nb_samples] = (float)data[i + MIC_BACK];
		micFront_cmplx_input[nb_samples] = (float)data[i + MIC_FRONT];

		nb_samples++;

		micRight_cmplx_input[nb_samples] = 0;
		micLeft_cmplx_input[nb_samples] = 0;
		micBack_cmplx_input[nb_samples] = 0;
		micFront_cmplx_input[nb_samples] = 0;

		nb_samples++;

		//stop when buffer is full
		if(nb_samples >= (2 * FFT_SIZE)){
			break;
		}
	}

	if(nb_samples >= (2 * FFT_SIZE)){
		/*	FFT proccessing
		*
		*	This FFT function stores the results in the input buffer given.
		*	This is an "In Place" function. 
		*/

		doFFT_optimized(FFT_SIZE, micRight_cmplx_input);
		doFFT_optimized(FFT_SIZE, micLeft_cmplx_input);
		doFFT_optimized(FFT_SIZE, micFront_cmplx_input);
		doFFT_optimized(FFT_SIZE, micBack_cmplx_input);

		/*	Magnitude processing
		*
		*	Computes the magnitude of the complex numbers and
		*	stores them in a buffer of FFT_SIZE because it only contains
		*	real numbers.
		*
		*/
		arm_cmplx_mag_f32(micRight_cmplx_input, micRight_output, FFT_SIZE);
		arm_cmplx_mag_f32(micLeft_cmplx_input, micLeft_output, FFT_SIZE);
		arm_cmplx_mag_f32(micFront_cmplx_input, micFront_output, FFT_SIZE);
		arm_cmplx_mag_f32(micBack_cmplx_input, micBack_output, FFT_SIZE);

		nb_samples = 0;

		sound_remote(micLeft_output);
	}
}


float* get_audio_buffer_ptr(BUFFER_NAME_t name){
	if(name == LEFT_CMPLX_INPUT){
		return micLeft_cmplx_input;
	}
	else if (name == RIGHT_CMPLX_INPUT){
		return micRight_cmplx_input;
	}
	else if (name == FRONT_CMPLX_INPUT){
		return micFront_cmplx_input;
	}
	else if (name == BACK_CMPLX_INPUT){
		return micBack_cmplx_input;
	}
	else if (name == LEFT_OUTPUT){
		return micLeft_output;
	}
	else if (name == RIGHT_OUTPUT){
		return micRight_output;
	}
	else if (name == FRONT_OUTPUT){
		return micFront_output;
	}
	else if (name == BACK_OUTPUT){
		return micBack_output;
	}
	else{
		return NULL;
	}
}


// control the motors from outside the regulator thread, for example in main.c to start/stop the robot
void set_enabled_motors(bool enable) {
	enabled_motors = enable;
}


uint8_t get_enabled_motors(void) {
    return enabled_motors;
}
