/*
 * Mutex.cpp
 *
 *  Created on: 6 oct. 2008
 *      Author: Jean-Marc Menaud
 */

#include "Mutex.h"


// Semaphore(1) dans le corps du constructeur creerait un objet temporaire :
// la classe de base doit etre initialisee dans la liste d'initialisation
Mutex::Mutex() : Semaphore(1), owner(NULL_THREAD) {
};

void Mutex::lock(){
	P();
	// proprietaire enregistre une fois le mutex obtenu (sinon un thread
	// en attente ecraserait le proprietaire actuel)
	owner = thread_get_current();
};

sextant_ret_t Mutex::unlock(){
	if (owner == thread_get_current()) {
		owner = NULL_THREAD;
		V();
		return SEXTANT_OK;
	}
	else return SEXTANT_ERROR;
};
