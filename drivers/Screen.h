#ifndef SEXTANT_SCREEN_H
#define SEXTANT_SCREEN_H

/**
 * @file Screen.h
 * @class Screen
 * @brief Affichage à l'écran en couleur. Le caractère '\\n' est pris en charge. Si l'écran est plein, un défilement
 * vers le bas est provoqué lors de la crétion d'une nouvelle ligne.
 */

#define CRT_REG_INDEX 0x3d4
#define CRT_REG_DATA  0x3d5
#define VIDEO   	0xb8000
#define ROWS 		25 // 25 lignes maximun pour un écran
#define COLUMNS	80 // 80 colonnes maximun pour un écran
#define CURSOR		'>' // caractère pour le curseur
#define BLINK_ON		1 // Clignotement
#define BLINK_OFF		0 // Clignotement

#include <sextant/types.h>
#include <hal/ioports.h>

/**
 * @struct screenCell
 * @brief Une case mémoire de la mémoire vidéo en mode texte.
 */
struct screenCell {
	unsigned char character;
	unsigned char colors;
} __attribute__ ((packed));
//__attribute__ ((packed)) : compile la structure en mémoire telle qu'elle est définie.


/**
 * Affiche le curseur à la position ('ligne','colonne').
 */
class Screen {
	/**
	 * Couleur de l'arrière-plan.
	 */
	Color background;
	/**
	 * Ligne courante.
	 */
	int row;
	/**
	 * Colonne courante.
	 */
	int column;
	/**
	 * Adresse de la première case de la mémoire vidéo.
	 *
	 * volatile : signifie que l'écriture et la lecture se font toujours
	 * en mémoire (certaines optimisations du compilateur permettent
	 * d'éviter la lecture ou l'écriture en mémoire en plaçant
	 * des variables dans des registres).
	 */
	static volatile screenCell* origin;

	int getRow();

	int getColumn();


	void setRow(int);

	void setColumn(int);

	int currentPosition();

	void advanceCurrentPosition();

	/***
	 * Modifie la position courante de la sortie sur l'écran
	 ***/
	void setPosition(int,int);
	/*
	 * Fonction de traduction : couleur -> code
	 */
	unsigned char encodeColor(Color);

	/*
	 * Fonction de traduction : clignotement + couleurs -> attribut
	 */
	unsigned char encodeAttribute(Color, Color);

	unsigned char encodeAttribute(Color , Color ,int);

	/**
	 * Affiche le curseur à la position ('ligne','colonne').
	 */
	void showCursor();
	/**
	 * Gère le défilement.
	 * Lorsque le curseur sort de l'écran, le texte est décalé d'une ligne vers le haut,
	 * libérant la dernière ligne.
	 * Le curseur se positionne en bas à gauche.
	 */
	void scroll(int nline);
public :

	void newLine();


	/**
	 * Efface l'écran en le coloriant avec la couleur indiquée.
	 */
	void clearScreen(Color background);

	/**
	 * Ecrit un caractère sur l'écran (caractère) à la position donnée (l,c)
	 * avec la couleur (fg) et l'attribut donné (bg).
	 */
	void printSingleChar(int l,int c,Color fg,Color bg,const char character);

	void printChar(Color fg,Color bg,const char character);

	/**
	 * Ecrit sur l'écran le caractère à la position donnée  avec l'attribut donné.
	 * Ne gère ni le caractère de passage à la ligne ('\n')
	 * ni le défilement.
	 * Corrige les erreurs de position.
	 */
	void printChar(int row, int column,Color foreground, Color background,const char character);

	/**
	 * Affiche la chaîne de  caractères sur l'écran à la position courante
	 * avec la couleur donnée.
	 */
	void printString(const char *str,Color foreground=WHITE);
	void printString(int l,int c,const char *str,Color foreground=WHITE);

	/**
	 * Affiche un entier à la position courante de couleur fg (blanc par defaut)
	 * Dans la base choisie (maximum 16). Par défaut, l'entier est affiché dans la base décimale en blanc.
	 */
	void printBase(unsigned int value,int base=10,Color fg=WHITE);

	void printNumber( const int value);
	void printNumber(int l,int c, const int value);

};
#endif
