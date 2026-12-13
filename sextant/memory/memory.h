/*
 * memory.h
 *
 *  Created on: 27 août 2008
 *      Author: jmenaud
 */

#ifndef MEMORY_H_
#define MEMORY_H_
#include <drivers/Screen.h>

 void mem_setup(void * begin, int size,Screen *ec);
 void *getmem(size_t nbytes);


void* operator new(size_t size);

#endif /* MEMORY_H_ */
