/*
 * SerialPort.h
 *
 *  Created on: 4 août 2008
 *      Author: jmenaud
 */

#ifndef SERIALPORT_H_
#define SERIALPORT_H_

#include <hal/ioports.h>

#define PORT_COM1 0x3F8

class SerialPort {
public :

	/**
	 * Envoie un caractère sur le port série. Le caractère '\n' est
	 * envoyé sous la forme "\r\n" pour être bien affiché par les terminaux.
	 */
	void writeChar(char c);

	void writeString(const char*);

	/**
	 * Envoie un entier dans la base choisie (de 2 à 36, 10 par défaut),
	 * comme Screen::printBase.
	 */
	void writeBase(unsigned int value,int base=10);

	/**
	 * Envoie un entier signé en décimal, comme Screen::printNumber.
	 */
	void writeNumber(const int value);

};
#endif /* SERIALPORT_H_ */
