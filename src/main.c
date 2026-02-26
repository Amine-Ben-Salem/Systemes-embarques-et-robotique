#include <stm32f4xx.h>
#include <system_clock_config.h>
#include "gpio.h"
#include "main.h"
#include "timer.h"


// Init function required by __libc_init_array
void _init(void) {}

// Simple delay function
void delay(unsigned int n)
{
    while (n--) {
        __asm__ volatile ("nop");
    }
}

int main(void)
{
    SystemClock_Config();

    // Enable GPIOD peripheral clock
    RCC->AHB1ENR    |= RCC_AHB1ENR_GPIODEN;
    RCC->AHB1ENR    |= RCC_AHB1ENR_GPIOBEN;
    
    // LED7 defined in main.h
    gpio_config_output_pushpull(BODY_LED);

    gpio_config_output_pushpull(LED1);
    gpio_config_output_pushpull(LED3);
    gpio_config_output_pushpull(LED5);
    gpio_config_output_pushpull(LED7);

    while (1) {
        gpio_toggle(LED1);
        delay(SystemCoreClock/160);
        gpio_toggle(LED1);
        delay(SystemCoreClock/160);

        gpio_toggle(LED3);
        delay(SystemCoreClock/160);
        gpio_toggle(LED3);
        delay(SystemCoreClock/160);

        gpio_toggle(LED5);
        delay(SystemCoreClock/160);
        gpio_toggle(LED5);
        delay(SystemCoreClock/160);

        gpio_toggle(LED7);
        delay(SystemCoreClock/160);
        gpio_toggle(LED7);
        delay(SystemCoreClock/160);
    }
}