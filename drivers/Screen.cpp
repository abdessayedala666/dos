#include "Screen.h"

// Ici nous allons manipuler un tableau ecran dont on fixe l'origine au début de la zone mémoire video.

volatile screenCell* Screen::origin = (volatile screenCell*)VIDEO;

unsigned char Screen::encodeAttribute(Color fg, Color bg,int blink) {
	unsigned char blinkFlag = blink == BLINK_ON;

	return fg | ((0x7 & bg) << 4) | (blinkFlag << 7);
}

unsigned char Screen::encodeAttribute(Color fg, Color bg) {
	return encodeAttribute(fg, bg, 0);
}

// Les accesseurs

int Screen::getRow(){
	return row;
}

int Screen::getColumn(){
	return column;
}

void Screen::setRow(int i){
	 row=i;
}

void Screen::setColumn(int i){
	 column=i;
}

int Screen::currentPosition(){
	return getRow() * COLUMNS + getColumn();
}

void Screen::advanceCurrentPosition(){
	int c = getColumn();
	int l = getRow();
	c=c+1;
	if(c >=COLUMNS){//hors de l'écran, trop à droite
		c = 0;
		l++;
		if(l>=ROWS){//hors de l'écran, trop bas
			scroll(1);
			l--;
		}
	}
	setColumn(c);
	setRow(l);
}

void Screen::newLine(){
	int c = getColumn();
	int l = getRow();

	c=0;
	l=l+1;

	if(l>=ROWS){//hors de l'écran, trop bas
			scroll(1);
			l--;
		}
	setColumn(c);
	setRow(l);
}

// Partie fonctionnelle



// Efface l'ecran avec pour couleur de fond bg

void Screen::clearScreen(Color bg) {
	background = bg;
	unsigned char attribute = encodeAttribute(background, background);
	for(int i = 0 ; i < ROWS*COLUMNS ; i++){
		origin[i].character = 0;
		origin[i].colors = attribute;
		setRow(0);
		setColumn(0);
	}
}

// Affiche un Caractere a la position courrante



void Screen::printChar(Color fg,Color bg,const char character) {

	printChar(getRow(),getColumn(), fg, bg, character);
	advanceCurrentPosition();
}

// Affiche un Caractere a la position donnée en parametre (l,c)

void Screen::printChar(int l,int c,Color fg,Color bg,const char character) {
	unsigned char attribute = encodeAttribute(fg, bg);

	//Si en dehors de l'écran, ne rien faire
	if ((c >=COLUMNS) || (l >= ROWS)) return;

	int position = l * COLUMNS + c; // position lineaire relative

	origin[position].character = character;
	origin[position].colors = attribute;
}

// Affiche une chaine de caractere a la position courante

void Screen::printString(int l,int c,const char *str,Color fg) {

	setRow(l);
	setColumn(c);
	printString(str,fg);
}

void Screen::printString(const char *str,Color fg) {
	int i=0;

	while(str[i]!='\0'){ // '\0' : caractère de fin
		if(str[i] == '\n'){ // '\n' : passage à la ligne
			newLine();
		}else
			printChar(fg,background, str[i]);
		i++;
	}
	//showCursor();
}

// Affiche le curseur (mais la postion courante ne change pas)

void Screen::showCursor(){
	int position = currentPosition();

	unsigned char attribute = encodeAttribute(WHITE, background,BLINK_ON);
	origin[position].character = CURSOR;
	origin[position].colors = attribute;

}

// gere le défilement de nline d'un coup. les nouvelles lignes ont pour fond la couler de fond courante

void Screen::scroll(int nline) {
	int i,j;

	for(i=0;i<ROWS;i++)
		for(j=0;j<COLUMNS;j++)
			if(i+nline<ROWS) {
				origin[(i*COLUMNS)+j].character = origin[((i + nline)* COLUMNS) + j].character;
				origin[(i*COLUMNS)+j].colors = origin[((i + nline)* COLUMNS) + j].colors;
			}
			else {
				origin[(i*COLUMNS)+j].character = 0;
				origin[(i*COLUMNS)+j].colors = background;
			}
}


void Screen::printNumber(int l,int c, const int value){
		static const char num[] = {'0','1','2','3','4','5','6','7','8','9'};
        int i,j;
        char result[40];
        char digits[36];
        int remainder;
        int count=0;
        int quotient=value;

        if(quotient<0) quotient=-quotient;

        digits[0]='0';

        if(quotient==0) count++;

		while (quotient!=0){
			 remainder = quotient % 10 ;
			 // pour passer chiffre suivant
			 quotient = (int) quotient/10;
			 // conversion du chiffre en caractere
			 digits[count]=(char) num[remainder];
			 count=count+1;
		 }

		// ajout du signe si valeur est négative
		 if (value<0){
			 digits[count]='-';
			 count=count+1;
		 }

		 for(i = 0, j=count-1 ; i< count ;i++, j--){
			 result[j]=digits[i];
		 }

		 // ajout du caractère de fin de chaine */
		 result[count]='\0';

		printString(l,c,result, WHITE);
}


void Screen::printNumber( const int value){
	printNumber(getRow(),getColumn(), value);

}

char int2char(unsigned int n, int base) {
	if (n < 10) return '0' + n;
	else {
		return 'A' + n - 10;
	}
}

void Screen::printBase(unsigned int value,int base,Color fg) {
	char buff[64], *cur = buff;

	if (base < 2 || base > 36) {
		return;
	}

	if (value == 0) {
		printString("0", fg);
	}
	else {
		while (value >= (unsigned int)base) {
			*cur = int2char(value % base, base);
			value /= base;

			cur++;
		}
		*cur = int2char(value, base);

		while (cur >= buff) 
		{
			printChar(fg, background, *cur);
			cur--;
		}
	}
}