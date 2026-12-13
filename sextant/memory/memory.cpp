/*
 * memory.cpp
 *
 *  Created on: 27 août 2008
 *      Author: jmenaud
 */
#include "memory.h"

void *heapStart;
int heapSize;
Screen *ec;

void mem_setup(void * begin, int size,Screen *screen) {
	heapStart=begin;
	heapSize=size;
	ec=screen;
}


void * getmem(size_t nbytes)
{
	void *address;
	char *temp;
	int i = (int) heapStart;
/*
	ec->newLine();
	ec->printString("Adresse de debut : ");
	ec->printBase((unsigned int) i,10,WHITE);
	ec->newLine();
	ec->printString("Taille passee en param de getmem : ");
	ec->printBase((unsigned int) nbytes,10,WHITE);
	ec->newLine();*/
	i=i+nbytes;
/*	ec->printString("Adresse de fin : ");
	ec->printBase((unsigned int) i,10,WHITE);
	ec->newLine();*/

	address = heapStart;
	heapStart = (void *) i;
	return address;

}

void* operator new(size_t size) {
	// return (void*)malloc((size_t)size);
	void * temp;
	temp = getmem(size);

	/*
	ec->printString("Entree dans constructeur, adresse :  ",WHITE);
	ec->printBase((unsigned int) temp,10,WHITE);
	ec->newLine();
	ec->printString("Entree dans constructeur, taille :  ",WHITE);
	//ec->printNumber(taille);
	ec->printBase((unsigned int) taille,10,WHITE);
	ec->newLine();*/

	return temp;
}
