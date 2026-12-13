/*
 * SerialPort.cpp
 *
 *  Created on: 4 août 2008
 *      Author: jmenaud
 */

#include "SerialPort.h"

void SerialPort::writeChar(char c) {
    if (c == '\n')
	writeChar('\r');
    // Attend que le registre d'émission soit vide (bit 5 du Line Status Register)
    while ((readByte(PORT_COM1 + 5) & 0x20) == 0);
    writeByte(c, PORT_COM1);
}

void SerialPort::writeString(const char *str) {
    int i = 0;
    while(str[i] != '\0'){
	writeChar(str[i]);
	i++;
    }
}

void SerialPort::writeBase(unsigned int value,int base) {
    static const char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char buff[32];
    int n = 0;

    if (base < 2 || base > 36)
	return;

    // Chiffres calculés du poids faible au poids fort...
    do {
	buff[n++] = digits[value % base];
	value /= base;
    } while (value != 0);

    // ... puis envoyés dans l'ordre inverse
    while (n > 0)
	writeChar(buff[--n]);
}

void SerialPort::writeNumber(const int value) {
    if (value < 0) {
	writeChar('-');
	writeBase(-(unsigned int)value);
    }
    else
	writeBase(value);
}
