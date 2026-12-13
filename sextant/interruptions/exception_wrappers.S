/*
 * Wrappers des exceptions du processeur (vecteurs 0 a 31 de l'IDT).
 *
 * Certaines exceptions empilent un code d'erreur, d'autres non. Pour que
 * le handler C recoive toujours la meme structure (voir exception_frame
 * dans exception.h), on empile un faux code d'erreur (0) pour celles qui
 * n'en ont pas.
 *
 * Etat de la pile au moment de l'appel a exception_handler :
 *
 *        eflags          <- empile par le CPU
 *        cs              <- empile par le CPU
 *        eip             <- empile par le CPU
 *        code d'erreur   <- empile par le CPU ou faux code (0)
 *        numero          <- empile par le wrapper
 *        eax ... edi     <- pushal
 *        &frame          <- argument de exception_handler
 *
 * Le handler ne revient jamais : on arrete le processeur.
 */
#define ASM_SOURCE 1

.file "exception_wrappers.S"

.text

/* Le handler C (defini dans exception.cpp) */
.extern exception_handler

/* Tableau des wrappers, partage avec exception.cpp */
.globl exception_wrapper_array


/* Exceptions SANS code d'erreur : on empile un faux code d'erreur */
.irp id, 0,1,2,3,4,5,6,7,9,15,16,18,19,20,22,23,24,25,26,27,28,31

	.p2align 2, 0x90

	exception_wrapper_\id:
	.type exception_wrapper_\id,@function

		pushl $0
		pushl $\id
		jmp   exception_common
.endr


/* Exceptions AVEC code d'erreur : il est deja sur la pile */
.irp id, 8,10,11,12,13,14,17,21,29,30

	.p2align 2, 0x90

	exception_wrapper_\id:
	.type exception_wrapper_\id,@function

		pushl $\id
		jmp   exception_common
.endr


	.p2align 2, 0x90
exception_common:
		/* Sauvegarde des registres generaux */
		pushal

		/* Le code C suppose que le direction flag est a 0 */
		cld

		/* Argument : adresse de la structure exception_frame */
		pushl %esp
		call  exception_handler

		/* On ne doit jamais revenir ici, mais au cas ou : on arrete tout */
1:		cli
		hlt
		jmp   1b


/* Construction du tableau exception_wrapper_array, partage avec exception.cpp */
.section ".rodata"
.p2align 5, 0x0
exception_wrapper_array:
	.irp id, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
		.long (exception_wrapper_\id)
	.endr
