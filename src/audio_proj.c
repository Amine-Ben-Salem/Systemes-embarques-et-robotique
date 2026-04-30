#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <audio/microphone.h>
#include <arm_math.h>

#include "audio_proj.h"
#include "main.h"
#include "fft.h"

//#define DEBUG_AUDIO  // ENABLE DEBUGGING OUTPUTS, COMMENT THE DEFINE TO DISABLE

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
#define MAX_FREQ   150
#define MIN_FREQ   15


/*
*	Simple function used to detect the highest value in a buffer
*	and to execute a motor command depending on it
*/
void sound_remote(float* data){
	float max_norm = MIN_VALUE_THRESHOLD;
	int16_t max_norm_index = -1; 

	//search for the highest peak
	for(uint16_t i = MIN_FREQ ; i <= MAX_FREQ ; i++){
		if(data[i] > max_norm){
			max_norm = data[i];
			max_norm_index = i;
		}
	}
	#ifdef DEBUG_AUDIO
	chprintf((BaseSequentialStream *)&SDU1," ----------------------------------------------------- \r\n");
	chprintf((BaseSequentialStream *)&SDU1, " Max Norme index =%d  \r\n",max_norm_index);
	#endif

	//RUN
	if(max_norm_index >= FREQ_RUN_L && max_norm_index <= FREQ_RUN_H){
        enabled_motors = 1;
		#ifdef DEBUG_AUDIO
    		float freq = max_norm_index * 15.625f;
			chprintf((BaseSequentialStream *)&SDU1, " freq=%.2f Hz \r\n",freq);
			chprintf((BaseSequentialStream *)&SDU1, " Enable motors =%d  \r\n",enabled_motors);
			chprintf((BaseSequentialStream *)&SDU1, " Max Norme =%2.f  \r\n",max_norm);
			chprintf((BaseSequentialStream *)&SDU1, " FREQUENCE MAX DETECTED \r\n");
		#endif
    }
	//SROP
	if(max_norm_index >= FREQ_STOP_L && max_norm_index <= FREQ_STOP_H){
        enabled_motors = 0;
		#ifdef DEBUG_AUDIO
    		float freq = max_norm_index * 16000.0f / FFT_SIZE;
			chprintf((BaseSequentialStream *)&SDU1," ----------------------------------------------------- \r\n");
			chprintf((BaseSequentialStream *)&SDU1," freq=%.2f Hz \r\n",freq);
			chprintf((BaseSequentialStream *)&SDU1, " Enable motors =%d  \r\n",enabled_motors);
			chprintf((BaseSequentialStream *)&SDU1, " Max Norme =%2.f  \r\n",max_norm);
			chprintf((BaseSequentialStream *)&SDU1, " FREQUENCE MIN DETECTED \r\n");
		#endif		
	}
	else {
		#ifdef DEBUG_AUDIO
			float freq = max_norm_index * 16000.0f / FFT_SIZE;
			chprintf((BaseSequentialStream *)&SDU1," ----------------------------------------------------- \r\n");
			chprintf((BaseSequentialStream *)&SDU1," freq=%.2f Hz \r\n",freq);
			chprintf((BaseSequentialStream *)&SDU1," NOTHING DETECTED \r\n");
			chprintf((BaseSequentialStream *)&SDU1, " Max Norme =%2.f  \r\n",max_norm);
		#endif
	}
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

// static THD_WORKING_AREA(waAudioProj, 1024);
// static THD_FUNCTION(AudioProj, arg) {

//     chRegSetThreadName(__FUNCTION__);
//     (void)arg;

//     while(1){

//         float* bufferCmplxInput = get_audio_buffer_ptr(LEFT_CMPLX_INPUT);

//         float* bufferOutput = get_audio_buffer_ptr(LEFT_OUTPUT);

//         //uint16_t size = ReceiveInt16FromComputer((BaseSequentialStream *) &SD3, bufferCmplxInput, FFT_SIZE);


// 		/*

// 		*   Optimized FFT

// 		*/

// 		chSysLock();

// 		doFFT_optimized(bufferCmplxInput,FFT_SIZE);

// 		chSysUnlock();

// 		/*

// 		*   End of optimized FFT

// 		*/

// 		chSysLock();

// 		arm_cmplx_mag_f32(bufferCmplxInput, bufferOutput, FFT_SIZE);

// 		chSysUnlock();
//     }
// }

// void audio_proj_start(void) {
// 	chThdCreateStatic(waAudioProj, sizeof(waAudioProj), NORMALPRIO, AudioProj, NULL);
// }

// control the motors from outside the regulator thread, for example in main.c to start/stop the robot
void set_enabled_motors(bool enable) {
	enabled_motors = enable;
}

uint8_t get_enabled_motors(void) {
    return enabled_motors;
}
