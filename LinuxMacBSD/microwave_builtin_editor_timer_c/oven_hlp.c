#include <stdint.h>
#include "mydefs.h"
#include "oven_hlp.h"
#include <stdio.h>

void ovenDisplay(uint32_t ms){
	printf("Oven::display %lu.%lus\n",(unsigned long)(ms/1000U),(unsigned long)((ms%1000U)/100U));
}

void ovenSetPwr(uint16_t watts){
	printf("Oven::set power to %u W\n",(unsigned)watts);
}

void ovenOff(void){
	printf("Oven::off\n");
}

void ovenOn(void){
	printf("Oven::on\n");
}
