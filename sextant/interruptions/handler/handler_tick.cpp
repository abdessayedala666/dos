#include "handler_tick.h"

int a = 0;
/**
 * Permet de compter le nombre d'interruption de l'horloge.
 */
volatile int tickCount = 0;
volatile int seconds =0;

void tickTock(int o) {
	tickCount = tickCount + 1;
	if(tickCount%1000==0) {
		seconds = seconds + 1;
		if(a == 9)
			a=0;
		else
			a++;
	}
}
