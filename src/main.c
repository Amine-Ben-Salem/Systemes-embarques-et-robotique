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

void blink1(GPIO_TypeDef *port, unsigned int pin,unsigned int n)
{
    gpio_toggle(port,pin);
    delay(SystemCoreClock/n);
    gpio_toggle(port,pin);
    delay(SystemCoreClock/n);
}

void blink2(GPIO_TypeDef *port, unsigned int pin,unsigned int n)
{
    gpio_toggle(port,pin);
    delay(SystemCoreClock/n);
}

void sequence1(unsigned int n)
{
    blink1(LED1,n);
    blink1(LED3,n);
    blink1(LED5,n);
    blink1(LED7,n);
}

void sequence2(unsigned int n)
{
    blink2(LED1,n);
    blink2(LED3,n);
    blink2(LED5,n);
    blink2(LED7,n);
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
    timer7_start();
    
    while (1) {
        sequence1(50);
        sequence2(50);
        sequence2(50);
        blink1(BODY_LED,32);
        blink1(BODY_LED,32);
    }
}