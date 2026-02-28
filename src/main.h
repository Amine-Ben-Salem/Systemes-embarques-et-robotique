#ifndef MAIN_H
#define MAIN_H

/* LEDs that can be used in this TP1
  LED1 			: GPIOD pin 5
  LED3 			: GPIO? pin ?
  LED5 			: GPIO? pin ?
  LED7 			: GPIO? pin ?
  FRONT_LED 	: GPIO? pin ?
  BODY_LED		: GPIO? pin ?
*/
#define LED1     	GPIOD, 5
#define LED3     	GPIOD, 6
#define LED5     	GPIOD, 10
#define LED7     	GPIOD, 11
#define FRONT_LED	GPIOD, 14
#define BODY_LED	GPIOB, 2


#define LED_USED	LED1

#endif /* MAIN_H_ */
