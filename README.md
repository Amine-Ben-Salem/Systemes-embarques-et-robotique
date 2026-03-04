# Introduction
Welcome to the second lab of MICRO-315!
- `⏱ Duration`: 5 hours.

## Goals
- Generate a low-level library for the e-puck2 robot written in C;
- The library targeted in this exercise is a motor control library allowing to set speed and position targets;

💡 All the documentation concerning the GNU embedded toolchain for ARM processors **arm-none-eabi** and the compiler GCC can be found in the subfolder `installpath/EPuck2_Utils/arm_gcc_toolchain/share/doc/gcc-arm-none-eabi/pdf`.

## Methodology
To achieve these goals, we will go through the following steps:
- Master PWM signals in the context of the EPuck-2 LEDs;
- Understand how a stepper motor works and leann how to program a stepper motor controller in C;
- Making a library out of the functions developed.

## ⚠ TODO before starting the Lab

- Ensure your local repository is correctly set up as indicated in the [Setting up Git for TPs](https://github.com/EPFL-MICRO-315/TPs-Student/wiki/Git-Setting-up-git-for-TPs) wiki page;

- To pull the TP2_Exercise branch, please refer to this [wiki page on fetching exercises and solutions](https://github.com/EPFL-MICRO-315/TPs-Wiki/wiki/Git-Fetching-Exercises-Solutions) or execute the following git commands:
```shell
git fetch reference # Update your local git index
git switch --track reference/TP2_Exercise

```

- This should create a local version of the remote TP2_Exercise branch and give you access to all the files of this lab;
- Don't forget to push this branch with the upstream enabled to your origin remote;

- Then, create a symbolic link to the ST library (won't compile otherwise) by running the `(Link Library ST)` task.
    <p float="left">
        <img src="pictures/linkSTLibrary.png" alt="drawing" width="200"/>
    </p>

# Part 1 - Programming a PWM signal to drive a LED
## 1.1 Introduction
During TP1, you used a timer and an interrupt routine to toggle a LED with a given frequency. Here, we are going to drive a LED using a PWM (Pulse Width Modulation) signal, which will allow us to change the visible intensity of the LED. To start, read through the wiki to learn more about the PWM configuration on STM32:
- 👉 [STM32-PWM](https://github.com/EPFL-MICRO-315/TPs-Wiki/wiki/STM32-PWM)

## 1.2 Configuration of the GPIO
- In this exercise, we will select the Pin 14 of the Port D: **PD14** that is connected to the channel 3 of the timer 4: **TIM4_CH3** as shown in the [**table 7 STM32F40xxx pin and ball definitions**](#figure-3)
- This GPIO is connected to the Front Led of the e-puck2 → it is perfect to test the effect of a PWM signal on the intensity of a LED!
>### Figure 3
>STM32F40xxx pin and ball definitions, from the datasheet
    <p float="left">
      <img src="pictures/datasheetpinAF.png" alt="drawing" width="700"/>
    </p>

>### Figure 4
>Configuration of the GPIO in alternate function mode, see Sec. 8 of the Reference Manual
    <p float="left">
      <img src="pictures/GPIOAF.png" alt="drawing" width="700"/>
    </p>

> `Task 1`
>- Create a function in **gpio.c** and **gpio.h** called **gpio_config_output_af_pushpull**
>- Use the Reference Manual to configure the pin in **Alternate Function (AF)** mode by changing bits in the **MODER** register

> `Task 2`
>- Use the Reference Manual to configure the register **AFR** to select the right alternate function for the pin 14 so that it is driven by the **Channel 3** of the **Timer 4**
>
>💡 Hints:
>   - Alternate function selection requires modifying bits in the **AFR** register of the **GPIOD**
>   - Consult the datasheet to get the **Alternate Function (AF)** number corresponding to the function and pin (or just at [this figure](#figure-4))
>   - Use this number in the reference manual (Sec 8.4.10) to identify how to set **AFRH14**


- The GPIO is now configured! Now let's configure the **Timer4** and **Channel 3** to obtain the desired PWM on PD14. Because they are on the same bus, **Timer 4** can be configured similarly to how **Timer 7** was configured in TP1;
- 💡 Find help on the [PWM wiki](https://github.com/EPFL-MICRO-315/TPs-Wiki/wiki/STM32-PWM) to configure the timer;

> `Task 3`
>- Determine the **Prescaler** and **Counter maximum** value for **Timer 4**
>- The blinking of the LED should be fast (something around **80 - 100Hz**) in order to not be visible to the human eye

- The final step: configuring **Channel 3** of **Timer4** for **Output Compare**;

> `Task 4`
>- Configure the three registers of **TIM4**: **CCMR2**, **CCR3**, **CCER** in order to obtain the PWM signal on pin 14
>   - Use **PWM mode 1**
>- Build and run your code
>   - 💡 Remember there is debugger with register visualization to check register bits
>- You can use the selector to change the value of **CCR3** → change the apparent intensity of the Front LED
>- Use the oscilloscope to visualize the PWM signal for different duty cycles
>
>💡 Hint:
>- Take a look at the reference manual to learn how to configure the timer to use the PWM

# Part 2 - Programming a library to drive the stepper motor of the e-puck2
First read through the wiki to learn more about the EPuck2 Motors.
  - 👉 [EPuck2-Motor](https://github.com/EPFL-MICRO-315/TPs-Wiki/wiki/EPuck2-Motor)

## 2.1 Functions implementation
All the functions are already declared in **motor.c** and **motor.h**, but it is up to you to complete them.
> `Task 5`
>- Make sure to be in the branch **TP2_Exercise**
>- Complete the necessary functions to control the two stepper motors in speed, direction or target position
>   - **identify** the pins of the MCU linked to the **H-bridges** controlling the left and right motors
>   - **look** at **motor.c** file in order to read the definitions of the functions to implement
>   - **write** a stepper motor driver for constant speed using timers **TIM6** and **TIM7** for the right and left motor using the timer interrupt to make one motor step
>   - Reuse the code of TP1 to help you in configuring the timers
>   - Use a timer frequency of about **100kHz**
>   - The speed will be given by the counter value you will assign to the **ARR** register
>   - The bigger **ARR** is, the slower the motor will turn
>   - Forbid speed above 13cm/s
>   - add motor.c in the **makefile** on the line listing the .c files to be compiled
>- Hint: Test these functions with a simple demo that moves forward for 10 cm, turns 180 degrees, and comes back to the starting point

>⚠⚠ **It is important to set each phase of the motor to 0 when the robot does not have to move, or if the program is stopped, to ensure that no phase is active continuously which might damage the motors!** ⚠⚠

## 2.2 Library
- Compile your project again to be sure to have the **.o** files;
- The idea here is to move  the **motor.c** file out of the project's folder but to leave **motor.o** and **motor.h**, using the file explorer window;
- In the Makefile, delete the mention to **motor.c** and add **motor.o** to the variable **LIB_OBJS**;
- Make sure the Makefile has been saved and you can now clean the project and remake it.

> `Task 6`
>- The effect on the results at the execution is the same, but what is the different from a developer point of view?
>- What are the advantages and disadvantages of this configuration?

- To understand how a library is generated, remember the figure [below](#figure-8) from the classes.
>### Figure 8
>Compilation process: library generation is highlighted in red.
    <p float="left">
      <img src="pictures/archive.png" alt="drawing" width="700"/>
    </p>

- Now, let's create a library archive that will contain **motor.o**, **gpio.o**, **timer.o** and **selector.o**:
  - Reopen the VSCode terminal (or open an external one and reconfigure the **PATH**);
  - Go to the directory containing the files of the projects (command **cd**) and type the following command:
  ```shell
  arm-none-eabi-ar -q libtp2.a gpio.o motor.o timer.o selector.o
  
  ```

- Now, in the file explorer window, a **libtp2.a** file should have appeared;
- Move out of the project's folder **motor.o**, **motor.c**, **gpio.o**, **gpio.c**, **timer.o**, **timer.c**, **selector.o** and **selector.h**;
- Edit the **Makefile** and delete all the mention to these files (.c and .o) and add **libtp2.a** to the variable **LIBS**;
- You should now be able to compile the project with a library rather than source code.

> `Task 7`
>- What difference do you observe?
>- When do is it best to use a library rather than simple object files?
>- Understand what **ar** is really doing by looking to its definition under https://en.wikipedia.org/wiki/Ar_(Unix)
> 
>💡 Hint: If your program (that includes the library) doesn't work, it might be that you made a mistake in your library.