#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <usbcfg.h>
//#include <motors.h>
//#include <camera/po8030.h>
#include <chprintf.h>
#include <spi_comm.h>
#include "proximity_proj.h"
#include "main.h"
//#include "pi_regulator.h"
//#include "process_image.h"

/* Envoi brut d'un tableau d'octets vers le PC (pour plotImage) */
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
    serial_start();
    proximity_start();
    calibrate_ir(); 
    //dcmi_start();
    //po8030_start();
    //motors_init();
    spi_comm_start();   // LEDs RGB + bouton utilisateur (via ESP32)

    //select_color_detection(GREEN_COLOR);
    //set_enabled_motors(true);

    //pi_regulator_start();
    //process_image_start();

    while (1){
        distance = min_distance();
        chThdSleepMilliseconds(200);
    }
}

/* Protection contre le stack smashing */
#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;
void __stack_chk_fail(void) { chSysHalt("Stack smashing detected"); }