#include "Keyboard.h"

extern volatile bool bufModified;
extern volatile char buf[256];
extern volatile int bufPos;
extern volatile bool key_pressed[126];

bool Keyboard::testChar() {//Retourne vrai si un caractère a été saisi au clavier
	return bufModified;
}

char Keyboard::getchar(){
	while(!bufModified);
	bufModified = false;
	bufPos = 0;
	return buf[0];
}

char* Keyboard::getString(){
	while(!bufModified);
	bufModified = false;
	bufPos = 0;
	return (char*)buf;
}

void Keyboard::set_leds(void) {
	writeByte(0x60, 0xED);
}

bool Keyboard::is_pressed(ui8_t sc) {
	return key_pressed[sc];
}
