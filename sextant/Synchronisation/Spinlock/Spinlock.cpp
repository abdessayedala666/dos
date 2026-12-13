/*
 * Spinlock.cpp
 *
 *  Created on: 3 oct. 2008
 *      Author: Jean-Marc Menaud
 */

#include "Spinlock.h"
#include <sextant/interruptions/irq.h>
#include <sextant/scheduling/preemptive/thread.h>

/*
 * Sur un seul processeur, desactiver les interruptions (cli) suffit a
 * empecher l'horloge de changer de thread pendant la section critique.
 * L'ancienne version masquait puis demasquait toutes les lignes du PIC,
 * y compris celles sans handler (une interruption d'un de ces
 * peripheriques provoquait alors une exception).
 */
void Spinlock::Take(int *lck){
	ui32_t f;

	for (;;) {
		disable_IRQs(f);
		if (TestAndSet(lck) == 0)
			break;
		// verrou pris par un autre thread : on le laisse avancer
		// (attendre ici interruptions coupees bloquerait la machine)
		restore_IRQs(f);
		if (thread_get_current() != NULL_THREAD)
			thread_yield();
	}
	flags = f;
}


void Spinlock::Release(int *lck){
	ui32_t f = flags;
	// ecriture de 0 apres toutes celles de la section critique
	__atomic_store_n(lck, 0, __ATOMIC_RELEASE);
	restore_IRQs(f);
}
