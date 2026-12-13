#ifndef _EXCEPTION_H_
#define _EXCEPTION_H_

/**
 * @file exception.h
 *
 * Gestion des exceptions du processeur (division par zero, faute de
 * page, faute de protection generale, ...).
 *
 * Toutes les exceptions sont redirigees vers un handler generique qui
 * envoie sur le port serie (COM1) un rapport "kernel panic" decrivant
 * l'erreur, puis arrete le processeur. Le port serie reste utilisable
 * meme quand le noyau est passe en mode graphique.
 *
 * Sans ce handler, l'IDT est vide pour ces vecteurs : le CPU provoque une
 * double faute, puis une triple faute, et la machine redemarre sans
 * aucune explication.
 *
 * @see Intel x86 doc, Vol 3, chapitre 6 (Interrupt and exception handling)
 */

#include <sextant/types.h>
#include <sextant/interruptions/idt.h>

/* Numeros des exceptions (imposes par Intel) */
#define EXCEPT_DIVIDE_ERROR                  0
#define EXCEPT_DEBUG                         1
#define EXCEPT_NMI_INTERRUPT                 2
#define EXCEPT_BREAKPOINT                    3
#define EXCEPT_OVERFLOW                      4
#define EXCEPT_BOUND_RANGE_EXCEDEED          5
#define EXCEPT_INVALID_OPCODE                6
#define EXCEPT_DEVICE_NOT_AVAILABLE          7
#define EXCEPT_DOUBLE_FAULT                  8
#define EXCEPT_COPROCESSOR_SEGMENT_OVERRUN   9
#define EXCEPT_INVALID_TSS                  10
#define EXCEPT_SEGMENT_NOT_PRESENT          11
#define EXCEPT_STACK_SEGMENT_FAULT          12
#define EXCEPT_GENERAL_PROTECTION           13
#define EXCEPT_PAGE_FAULT                   14
#define EXCEPT_FLOATING_POINT_ERROR         16
#define EXCEPT_ALIGNEMENT_CHECK             17
#define EXCEPT_MACHINE_CHECK                18
#define EXCEPT_SIMD_FLOATING_POINT          19

/**
 * Contexte du processeur au moment de l'exception, tel qu'il est
 * construit sur la pile par exception_wrappers.S (adresses croissantes).
 */
struct exception_frame
{
  /* Empiles par pushal */
  ui32_t edi;
  ui32_t esi;
  ui32_t ebp;
  ui32_t esp_pushal; /* inutile : esp apres empilement par le CPU */
  ui32_t ebx;
  ui32_t edx;
  ui32_t ecx;
  ui32_t eax;

  /* Empiles par le wrapper */
  ui32_t number;
  ui32_t error_code; /* 0 si l'exception n'a pas de code d'erreur */

  /* Empiles par le CPU */
  ui32_t eip;
  ui32_t cs;
  ui32_t eflags;
} __attribute__((packed));

/**
 * Installe dans l'IDT le handler generique pour les 32 exceptions du
 * processeur. A appeler apres idt_setup().
 */
sextant_ret_t exception_setup(void);

/**
 * Handler generique appele par les wrappers assembleur : envoie le
 * rapport de panique sur le port serie et arrete la machine. Ne revient
 * jamais.
 */
extern "C" void exception_handler(struct exception_frame *frame);

#endif
