/* ###################################################################
 **     Filename    : main.c
 **     Project     : assess2
 **     Processor   : MKL25Z128VLK4
 **     Version     : Driver 01.01
 **     Compiler    : GNU C Compiler
 **     Date/Time   : 2022-11-14, 14:23, # CodeGen: 0
 **     Abstract    :
 **         Main module.
 **         This module contains user's application code.
 **     Settings    :
 **     Contents    :
 **         No public methods
 **
 ** ###################################################################*/
/*!
 ** @file main.c
 ** @version 01.01
 ** @brief
 **         Main module.
 **         This module contains user's application code.
 */
/*!
 **  @addtogroup main_module main module documentation
 **  @{
 */
/* MODULE main */

/* Including needed modules to compile this module/procedure */
#include "Cpu.h"
#include "Events.h"
#include "rled.h"
#include "TU1.h"
#include "gled.h"
#include "bled.h"
#include "TU2.h"
#include "TSS1.h"
/* Including shared modules, which are used for whole project */
#include "PE_Types.h"
#include "PE_Error.h"
#include "PE_Const.h"
#include "IO_Map.h"
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
/* User includes (#include below this line is not maintained by Processor Expert) */

// predefine colours in #Hexcode format
#define RED 0xFF0000
#define ORANGE 0xFF5600
#define YELLOW 0xFFF000
#define GREEN 0x00FF00
#define AQUA 0x08FFE5
#define BLUE 0x0000FF
#define PURPLE 0xB900FF
#define MAGENTA 0xFF00BD
#define WHITE 0xFFFFFF
#define BLACK 0x000000
#define BRIGHTNESS 0.02

#define CLR_BASE_MULT 0x101 // 0xFF * 0x101 = 65535 = 0xFFFF
#define HEX_MAX_VAL 0xFFFFFF // sentinel checking purposes for colour

#define ROUNDS 50

int seed = 0; // initialise seed
// also, y no built in unix time
// every other device has it
// its just starting the count from 1/1/1970 @ UTF+0 cant be that hard
// if my 10 year old casio baby G has one so should this piece of plastic

// function prototypes
void start_blink(bool blink);
uint32_t conv_val(int x);

/*------------------ beginning of code block for initialising colours --------------------- */

typedef struct Clr {
	unsigned char r;
	unsigned char g;
	unsigned char b;
} Clr;

// uses hexadecimal as argument to minimise number of function parameters for easier input from coding perspective
Clr clr_init(uint32_t hexcode) {
	if (!(hexcode <= HEX_MAX_VAL))
		return; // sentinel guard clause, just in case

	Clr clr;
	int r, g, b;
	// could've used strings, but oh well
	r = (hexcode - (hexcode % 0x10000));
	g = (hexcode % 0x10000) - (hexcode % 0x100);
	b = hexcode % 0x100;

	// set brightness at 2% because TOO BRIGHT MY EYES
	clr.r = (unsigned char) round((r / 0x10000) * BRIGHTNESS);
	clr.g = (unsigned char) round((g / 0x100) * BRIGHTNESS);
	clr.b = (unsigned char) round(b * BRIGHTNESS);

	return clr;
}

void clr_set(uint32_t hexcode) {
	Clr colour = clr_init(hexcode);

	// use CLR_BASE_MULT = 0xFFFF/255 = 257 to multiply by rgb value (difference of two squares)
	// since using 0xFFFF * (colour.r/255) could cause implicit typing errors with the compiler (float to int)
	rled_SetRatio16(rled_DeviceData, (CLR_BASE_MULT * colour.r));
	gled_SetRatio16(gled_DeviceData, (CLR_BASE_MULT * colour.g));
	bled_SetRatio16(bled_DeviceData, (CLR_BASE_MULT * colour.b));

}

/*------------------ end of code block for initialising colours --------------------- */

/*------------------ start of code block for utility functions --------------------- */
// wait/delay function
void wait(unsigned int ms) {
	unsigned int c = 0;
	while (c < ms) {
		int i = 0;
		for (i; i < 1250; i++)
			;
		c++;
	}
}

uint32_t conv_val(int x) { // I don't like writing ternary statements every time
	return x == 1 ? RED : x == 2 ? GREEN : BLUE;
}

unsigned char conv_pos(int pos) { // Same thing, practically repeat of conv_val
	unsigned char res = pos < 21 ? 1 : (pos >= 21 && pos < 42) ? 2 : 3;
	return res;
}

// allows organisation of interval, colour and iterations in one function
void blink(unsigned int time, uint32_t hexcode, unsigned int iter) {
	int i = 0;
	for (i; i < iter; i++) {
		clr_set(hexcode);
		wait(time);
		clr_set(BLACK);
		wait(time);
	}
}

// handles retrieving user input and returns 0 to signal no slider contact
unsigned char get_input() {
	TSS_Task();
	int t = TSS1_cKey0.Events.Touch, p = TSS1_cKey0.Position;
	unsigned char res = p < 21 ? 1 : (p >= 21 && p < 42) ? 2 : 3;
	return t ? res : 0;
}

// condense input logic into handler with set parameters for different states of play
unsigned char accept_input(unsigned int time, bool isPlay) {
	unsigned int count = 0, prev;

	for (;;) {
		TSS_Task();
		unsigned char pos = get_input();
		if (!pos)
			return 0;

		if (!isPlay)
			start_blink(true); // !isPlay ==> the game is in "start" mode
		else {
			clr_set(conv_val(pos));
			prev = pos;
			wait(1);
			TSS_Task();
			pos = get_input();
			if (pos != prev)
				count = 0; // ensures that repositioning finger requires user to hold it for the whole second again to confirm
		}
		count++;
		wait(1);
		if (count == time)
			break;
	}

	return prev;
}

/*------------------ end of code block for utility functions --------------------- */

/*------------------ beginning of code block for starting game --------------------- */

void start_blink(bool blink) {

	if (blink)
		clr_set(PURPLE);
	else {
		bool on = true;
		unsigned int i;
		for (i = 0; true; i++) { // allows slider to accept user input while blinking
			seed++;
			clr_set(on ? YELLOW : BLACK);
			wait(1);
			TSS_Task();
			if (TSS1_cKey0.Events.Touch)
				break;
			if (i % 500 == 0)
				on = !on; // defines interval between blinks (500ms)
		}
	}
}

void start_handler() {
	unsigned int start = 0;

	for (;;) {
		TSS_Task();
		seed++; // uses time between pending game start to starting game as seed
		start_blink(false);
		start = (unsigned int) accept_input(2000, false);
		if (start != 0) {
			clr_set(BLACK);
			wait(2000);
			return;
		}
	}

}

/*------------------ end of code block for starting game --------------------- */

/*------------------ beginning of code block for playing game --------------------- */

// difficulty curve for intervals between flashes, because why not
unsigned int play_alt_diff(int r) {
	int tau = (r / 20) * -1;
	return (int) (300 * (int) (round(exp(tau))) + 200); // 300exp(-r/20) + 200
}

void play_game_over() {
	blink(350, ORANGE, 4);
}

uint32_t play_switch_state(uint32_t state) {
	uint32_t res;
	switch (state) {
	case RED:
		res = GREEN;
		break;
	case GREEN:
		res = BLUE;
		break;
	case BLUE:
		res = RED;
		break;
	}
}

// generates rainbow flashing sequence to signify win
void play_win_rgb() {
	uint32_t initClr = 0xFF0000;
	int i, state = RED;
	for (i = 0; i < 10; i++) {
		for (i = 0; i < 0xFF; i++) {
			clr_set(initClr);
			if (state == RED) {
				initClr += 0x100;
			} else if (state == GREEN) {
				initClr += 0x1;
			} else if (state == BLUE) {
				initClr += 0x10000;
			}
			wait(10);
		}
		for (i = 0; i < 0xFF; i++) {
			clr_set(initClr);
			if (state == RED) {
				initClr -= 0x10000;
			} else if (state == GREEN) {
				initClr -= 0x100;
			} else if (state == BLUE) {
				initClr -= 0x1;
			}
			wait(10);
		}
		state = play_switch_state(state);
	}
	return;
}

unsigned char play_compare() {
	for (;;) {
		unsigned char res = accept_input(1000, true);
		if (res)
			return res; // locks program until user input defined
		else
			clr_set(AQUA);
	}
}

unsigned char * play_gen_rand_seq() {
	unsigned int i = 0;

	srand(seed);

	static unsigned char seq[ROUNDS];
	for (i; i < ROUNDS; i++) {
		*(seq + i) = rand() % 3 + 1;
	}

	return seq;
}

void play_handler() {

	unsigned char *seq = play_gen_rand_seq(); // pre-generate sequence

	unsigned int i, j;
	for (i = 0; i < ROUNDS; i++) {
		unsigned int diff = play_alt_diff(i);

		for (j = 0; j < i + 1; j++) {
			unsigned int clr = conv_val(seq[j]); // plays sequence first
			blink(diff, clr, 1);
		}

		for (j = 0; j < i + 1; j++) { // check input
			TSS_Task();
			unsigned char input = play_compare();
			if (!(input == seq[j])) {
				play_game_over();
				return; // considered automatic fail if even one wrong input: exits play
			}
			clr_set(BLACK);
			wait(1000);
			TSS_Task();
		}

		wait(2000);
	}

	play_win_rgb(); // only way program reaches here => player wins all 50 rounds
	return;
}

/*------------------ end of code block for playing game --------------------- */

void end_handler() {
	blink(500, MAGENTA, 4);
	return;
}

void game_handler() {
	start_handler();
	play_handler();
	end_handler();
	wait(1000);
}

/*lint -save  -e970 Disable MISRA rule (6.3) checking. */
int main(void)
/*lint -restore Enable MISRA rule (6.3) checking. */
{
	/* Write your local variable definition here */

	/*** Processor Expert internal initialization. DON'T REMOVE THIS CODE!!! ***/
	PE_low_level_init();
	/*** End of Processor Expert internal initialization.                    ***/
	TSS1_Configure();
	/* Write your code here */
	/* For example: for(;;) { } */

	for (;;) {
		game_handler();
	}

	/*** Don't write any code pass this line, or it will be deleted during code generation. ***/
	/*** RTOS startup code. Macro PEX_RTOS_START is defined by the RTOS component. DON'T MODIFY THIS CODE!!! ***/
#ifdef PEX_RTOS_START
	PEX_RTOS_START(); /* Startup of the selected RTOS. Macro is defined by the RTOS component. */
#endif
	/*** End of RTOS startup code.  ***/
	/*** Processor Expert end of main routine. DON'T MODIFY THIS CODE!!! ***/
	for (;;) {
	}
	/*** Processor Expert end of main routine. DON'T WRITE CODE BELOW!!! ***/
} /*** End of main routine. DO NOT MODIFY THIS TEXT!!! ***/

/* END main */
/*!
 ** @}
 */
/*
 ** ###################################################################
 **
 **     This file was created by Processor Expert 10.5 [05.21]
 **     for the Freescale Kinetis series of microcontrollers.
 **
 ** ###################################################################
 */
