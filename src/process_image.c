#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>
#include <leds.h>
 
#include "process_image.h"
#include "main.h"
 
static float distance_cm = 0;
static uint16_t line_position = IMAGE_BUFFER_SIZE/2;
 
static color_detection_t detect_color = RED_COLOR;
 
static BSEMAPHORE_DECL(image_ready_sem, TRUE);
 
/*
 *  Returns the line's width extracted from the image buffer given
 *  Returns 0 if line not found
 */
uint16_t extract_line_width(uint8_t *buffer){
 
	uint16_t i = 0, begin = 0, end = 0, width = 0;
	uint8_t stop = 0, wrong_line = 0, line_not_found = 0;
	uint32_t mean = 0;
 
	uint16_t last_width = PXTOCM/GOAL_DISTANCE;
 
	// Calcul de la moyenne — SANS chprintf pour ne pas flooder le serial
	for(uint16_t i = 0 ; i < IMAGE_BUFFER_SIZE ; i++){
		mean += buffer[i];
	}
	mean /= IMAGE_BUFFER_SIZE;
 
	do{
		wrong_line = 0;
 
		while(stop == 0 && i < (IMAGE_BUFFER_SIZE - WIDTH_SLOPE)){
		    if(buffer[i] > mean && buffer[i+WIDTH_SLOPE] < 30){
		        begin = i;
		        stop = 1;
		    }
		    i++;
		}
 
		if(i < (IMAGE_BUFFER_SIZE - WIDTH_SLOPE) && begin){
		    stop = 0;
		    while(stop == 0 && i < IMAGE_BUFFER_SIZE){
		        if(buffer[i] > mean && buffer[i-WIDTH_SLOPE] < mean){
		            end = i;
		            stop = 1;
		        }
		        i++;
		    }
		    if(i > IMAGE_BUFFER_SIZE || !end){
		        line_not_found = 1;
		    }
		} else {
		    line_not_found = 1;
		}
 
		if(!line_not_found && (end-begin) < MIN_LINE_WIDTH){
			i = end;
			begin = 0;
			end = 0;
			stop = 0;
			wrong_line = 1;
			chprintf((BaseSequentialStream *) &SDU1, "Line too small\n");
		}
	}while(wrong_line);
 
	if(line_not_found){
		chprintf((BaseSequentialStream *) &SDU1, "Line not found\n");
		return 0; // → distance_cm sera mis à 0 → moteurs s'arrêtent
	} else {
		last_width = width = (end - begin);
		line_position = (begin + end)/2;
		chprintf((BaseSequentialStream *) &SDU1, "Line found: begin=%d end=%d width=%d pos=%d\n",
				 begin, end, width, line_position);
	}
 
	if((PXTOCM/width) > MAX_DISTANCE && width != 0){
		chprintf((BaseSequentialStream *) &SDU1, "Returning max distance\n");
		return PXTOCM/MAX_DISTANCE;
	} else {
		return width;
	}
}
 
static THD_WORKING_AREA(waCaptureImage, 256);
static THD_FUNCTION(CaptureImage, arg) {
 
    chRegSetThreadName(__FUNCTION__);
    (void)arg;
 
	po8030_advanced_config(FORMAT_RGB565, 0, USED_LINE, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
	dcmi_enable_double_buffering();
	dcmi_set_capture_mode(CAPTURE_ONE_SHOT);
	dcmi_prepare();
 
    while(1){
		dcmi_capture_start();
		wait_image_ready();
		chBSemSignal(&image_ready_sem);
    }
}
 
static THD_WORKING_AREA(waProcessImage, 1024);
static THD_FUNCTION(ProcessImage, arg) {
 
    chRegSetThreadName(__FUNCTION__);
    (void)arg;
 
	uint8_t *img_buff_ptr;
	uint8_t image[IMAGE_BUFFER_SIZE] = {0};
	uint16_t lineWidth = 0;
	bool send_to_computer = true;
 
    while(1){
        chBSemWait(&image_ready_sem);
		img_buff_ptr = dcmi_get_last_image_ptr();
 
		switch(detect_color){
			case RED_COLOR:
				toggle_rgb_led(USED_RGB_LED, RED_LED, INTENSITY_RGB_LED);
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
					image[i/2] = (uint8_t)img_buff_ptr[i] & 0xF8;
				}
				break;
			case GREEN_COLOR:
				toggle_rgb_led(USED_RGB_LED, GREEN_LED, INTENSITY_RGB_LED);
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
					image[i/2] = (((uint8_t)img_buff_ptr[i] & 0x07) << 5)
							   + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);
				}
				break;
			case BLUE_COLOR:
				toggle_rgb_led(USED_RGB_LED, BLUE_LED, INTENSITY_RGB_LED);
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
					image[i/2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;
				}
				break;
		}
 
		lineWidth = extract_line_width(image);
 
		if(lineWidth){
			distance_cm = PXTOCM / lineWidth;
		} else {
			distance_cm = 0; // Pas de ligne → stop moteurs via pi_regulator
		}
 
		if(send_to_computer){
			SendUint8ToComputer(image, IMAGE_BUFFER_SIZE);
		}
		send_to_computer = !send_to_computer;
    }
}
 
float get_distance_cm(void){
	return distance_cm;
}
 
uint16_t get_line_position(void){
	return line_position;
}
 
void process_image_start(void){
	chThdCreateStatic(waProcessImage, sizeof(waProcessImage), NORMALPRIO, ProcessImage, NULL);
	chThdCreateStatic(waCaptureImage, sizeof(waCaptureImage), NORMALPRIO, CaptureImage, NULL);
}
 
void select_color_detection(color_detection_t choice_detect_color){
	set_rgb_led(USED_RGB_LED, 0, 0, 0);
	detect_color = choice_detect_color;
}