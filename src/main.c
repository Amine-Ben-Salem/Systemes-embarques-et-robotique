#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <usbcfg.h>
#include <chprintf.h>

// In order to be able to use the RGB LEDs and User button
// These funtcions are handled by the ESP32 and the communication with the uC is done via SPI
#include <spi_comm.h>
#include "proximity_proj.h"
#include "main.h"


void SendUint8ToComputer(uint8_t *data, uint16_t size) {
    chSequentialStreamWrite((BaseSequentialStream *)&SD3, (uint8_t *)"START", 5);
    chSequentialStreamWrite((BaseSequentialStream *)&SD3, (uint8_t *)&size, sizeof(uint16_t));
    chSequentialStreamWrite((BaseSequentialStream *)&SD3, data, size);
}

messagebus_t bus;
MUTEX_DECL(bus_lock);
CONDVAR_DECL(bus_condvar);
static void serial_start(void) {
    static SerialConfig ser_cfg = { 115200, 0, 0, 0 };
    sdStart(&SD3, &ser_cfg);
}

static uint64_t distance = 0;

int main(void) {
    halInit();
    chSysInit();
    mpu_init();
    messagebus_init(&bus, &bus_lock, &bus_condvar);
    usb_start();
    //starts the serial communication
    serial_start();
    proximity_start();
    calibrate_ir(); 
    spi_comm_start();   // LEDs RGB + bouton utilisateur (via ESP32)
    //start the USB communication
    usb_start();
    //inits the motors
    motors_init();

    //starts RGB LEDS and User button managment
    spi_comm_start();

    while (1){
        distance = min_distance();
        chThdSleepMilliseconds(200);
    }
}

/* STACK SMASHING PROTECTION (VERY IMPORTANT !!!) */
#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;
void __stack_chk_fail(void) { chSysHalt("Stack smashing detected"); }