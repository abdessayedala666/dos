/*
 * Semaphore.cpp
 *
 *  Created on: 3 oct. 2008
 *      Author: Jean-Marc Menaud
 */

#include "Semaphore.h"

int Semaphore::sem = 0;

/*
 * P() et V() s'executent entierement interruptions desactivees : sinon
 * l'horloge peut changer de thread entre la modification de value et
 * l'entree dans la file d'attente, et un reveil (V) est perdu.
 * Sur un seul processeur, cela suffit a rendre P() et V() atomiques.
 */
void Semaphore::P(){
	ui32_t flags;

	disable_IRQs(flags);
	value=value-1;
	if (value<0) {
		sched_set_waiting(thread_get_current(),sem_id);
		thread_wait(); // les interruptions reviennent avec le thread suivant
	}
	restore_IRQs(flags);
};

int Semaphore::getValue(){
	return value;
}

void Semaphore::V(){
	ui32_t flags;

	disable_IRQs(flags);
	value=value+1;
	if (value<=0) {
		// au moins un thread attend : on en reveille un
		struct thread *thr = pop_in_waiting_queue(sem_id);
		if (thr != NULL_THREAD)
			sched_set_ready(thr);
	}
	restore_IRQs(flags);
};


