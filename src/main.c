#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <sensors/proximity.h>
#include <motors.h>
#include <audio/microphone.h>
#include <arm_math.h>
#include <leds.h>


#include <audio/play_sound_file.h>
#include <audio/play_melody.h>
#include <audio/audio_thread.h>

// In order to be able to use the RGB LEDs and User button
// These funtcions are handled by the ESP32 and the communication with the uC is done via SPI
#include <spi_comm.h>

#include "audio_proj.h"
#include "fft.h"
#include "proximity_proj.h"
#include "pi_regulator.h"
#include "main.h"
#include "melody_proj.h"


messagebus_t bus;
MUTEX_DECL(bus_lock);
CONDVAR_DECL(bus_condvar);

static void serial_start(void) {
    static SerialConfig ser_cfg = { 115200, 0, 0, 0 };
    sdStart(&SD3, &ser_cfg);
}


int main(void) {
    halInit();
    chSysInit();
    mpu_init();

    //starts the serial communication
    serial_start();

    // proximity sensor initialization and calibration
    messagebus_init(&bus, &bus_lock, &bus_condvar);
    proximity_start();
    calibrate_ir(); 

    //start the USB communication
    usb_start();
    //starts RGB LEDS and User button managment
    spi_comm_start();

    //inits the motors
    motors_init();

    mic_start(&processAudioData);

    dac_start();
    playMelodyStart();
    playSoundFileStart();
    chThdSleepMilliseconds(200);
    setSoundFileVolume(VOLUME_MAX/5);
    
    set_enabled_motors(false); // we start with the motors disabled for now
    set_body_led(1);           // mode off by default
    pi_regulator_start(); // starts the PI regulator thread, which will handle the motors

    systime_t time;

    while (1){
        time = chVTGetSystemTime();

        get_IR_distance();

        //Main thread frequency
        chThdSleepUntilWindowed(time, time + MS2ST(50));
    }
}

/* STACK SMASHING PROTECTION (VERY IMPORTANT !!!) */
#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;
void __stack_chk_fail(void) { chSysHalt("Stack smashing detected"); }