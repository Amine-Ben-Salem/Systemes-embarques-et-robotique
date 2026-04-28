#include <ch.h>
#include <hal.h>
#include <math.h>
#include <arm_math.h>
#include <arm_const_structs.h>

#include "fft.h"
#include "main.h"


/*
*	Wrapper to call a very optimized fft function provided by ARM
*	which uses a lot of tricks to optimize the computations
*/
void doFFT_optimized(uint16_t size, float* complex_buffer){
	if(size == FFT_SIZE)
		arm_cfft_f32(&arm_cfft_sR_f32_len1024, complex_buffer, 0, 1);
}