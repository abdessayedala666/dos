#ifndef SEXTANT_IOPORTS_H
#define SEXTANT_IOPORTS_H

/**
 * Fonctions d'accés au bus d'entrées-sorties
 */



#include <sextant/types.h>

// write value (word) on port
void writeDWord(ui32_t value,int port);

// read one word from port
ui32_t readDWord(int port);

// write value (word) on port
void writeWord(ui16_t value,int port);

// read one word from port
ui16_t readWord(int port);

unsigned char readByte(int port);

/**
 * Fonction permettant d'écrire un octet (caractère non signé) sur un port d'entrées/sorties
 */
void writeByte(unsigned char value, int port);

#endif
