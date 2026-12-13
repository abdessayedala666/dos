#include "exception.h"
#include <drivers/SerialPort.h>

/* Tableau des wrappers, defini dans exception_wrappers.S */
extern vaddr_t exception_wrapper_array[EXCEPT_NUM];

/* Nom et explication de chaque exception */
static const char *exception_names[EXCEPT_NUM] = {
	"Division par zero (#DE)",
	"Debug (#DB)",
	"Interruption non masquable (NMI)",
	"Point d'arret (#BP)",
	"Debordement (#OF)",
	"Depassement de BOUND (#BR)",
	"Instruction invalide (#UD)",
	"Coprocesseur non disponible (#NM)",
	"Double faute (#DF)",
	"Coprocessor segment overrun",
	"TSS invalide (#TS)",
	"Segment non present (#NP)",
	"Faute de segment de pile (#SS)",
	"Faute de protection generale (#GP)",
	"Faute de page (#PF)",
	"Reservee",
	"Erreur virgule flottante x87 (#MF)",
	"Controle d'alignement (#AC)",
	"Machine check (#MC)",
	"Erreur virgule flottante SIMD (#XM)",
	"Virtualisation (#VE)",
	"Protection de controle (#CP)",
	"Reservee", "Reservee", "Reservee", "Reservee", "Reservee", "Reservee",
	"Injection d'hyperviseur (#HV)",
	"Communication VMM (#VC)",
	"Securite (#SX)",
	"Reservee"
};

static const char *exception_explanations[EXCEPT_NUM] = {
	"Une instruction DIV ou IDIV a divise par zero (ou le resultat ne tient pas).",
	"Exception de debogage (pas a pas ou point d'arret materiel).",
	"Interruption non masquable : erreur materielle grave.",
	"Instruction INT3 executee sans debogueur.",
	"Instruction INTO executee alors que le drapeau OF etait a 1.",
	"Instruction BOUND : l'indice est hors des bornes du tableau.",
	"Le processeur ne reconnait pas l'instruction (code corrompu, mauvais saut ?).",
	"Instruction flottante executee alors que le FPU n'est pas disponible.",
	"Une exception s'est produite pendant le traitement d'une autre exception.",
	"Erreur du coprocesseur (obsolete).",
	"Le segment d'etat de tache (TSS) est invalide.",
	"Le segment ou la porte reference n'est pas present.",
	"Debordement de pile ou segment de pile invalide.",
	"Acces memoire ou instruction interdit (privilege, segment, IDT...).",
	"Acces a une adresse virtuelle non mappee ou interdite (voir CR2).",
	"Exception reservee par Intel.",
	"Erreur dans une operation flottante x87.",
	"Acces memoire non aligne alors que le controle d'alignement est actif.",
	"Erreur materielle detectee par le processeur.",
	"Erreur dans une operation flottante SSE.",
	"Violation detectee par la virtualisation.",
	"Violation de la protection du flot de controle.",
	"Exception reservee par Intel.", "Exception reservee par Intel.",
	"Exception reservee par Intel.", "Exception reservee par Intel.",
	"Exception reservee par Intel.", "Exception reservee par Intel.",
	"Exception injectee par l'hyperviseur.",
	"Exception de communication avec le VMM.",
	"Evenement de securite.",
	"Exception reservee par Intel."
};

sextant_ret_t exception_setup(void) {
	for (int i = 0; i < EXCEPT_NUM; i++) {
		sextant_ret_t retval = idt_set_handler(EXCEPT_BASE + i,
				exception_wrapper_array[i], 0 /* CPL0 routine */);
		if (retval != SEXTANT_OK)
			return retval;
	}
	return SEXTANT_OK;
}

/* Envoie 'valeur' en hexadecimal sur 8 chiffres (complete par des zeros) */
static void writeHex(SerialPort &serial, ui32_t value) {
	serial.writeString("0x");
	for (int shift = 28; shift > 0 && (value >> shift) == 0; shift -= 4)
		serial.writeChar('0');
	serial.writeBase(value, 16);
}

static void writeRegister(SerialPort &serial, const char *name, ui32_t value) {
	serial.writeString(name);
	serial.writeString("=");
	writeHex(serial, value);
	serial.writeString("   ");
}

/* Detail du code d'erreur pour les exceptions qui en ont un */
static void writeErrorCodeDetail(SerialPort &serial, ui32_t number, ui32_t code) {
	switch (number) {
	case EXCEPT_PAGE_FAULT:
		serial.writeString((code & 0x1) ? "  Page presente, acces interdit"
		                             : "  Page non presente");
		serial.writeString((code & 0x2) ? ", en ecriture" : ", en lecture");
		serial.writeString((code & 0x4) ? ", mode utilisateur" : ", mode noyau");
		break;

	case EXCEPT_INVALID_TSS:
	case EXCEPT_SEGMENT_NOT_PRESENT:
	case EXCEPT_STACK_SEGMENT_FAULT:
	case EXCEPT_GENERAL_PROTECTION:
		if (code == 0)
			break;
		/* Code d'erreur de type "selecteur" (Intel vol 3, 6.13) */
		if (code & 0x2) {
			serial.writeString("  Entree de l'IDT numero ");
			serial.writeNumber(code >> 3);
			if ((code >> 3) >= IRQ_BASE && (code >> 3) <= IRQ_MAX)
				serial.writeString(" (IRQ sans handler)");
		} else {
			serial.writeString((code & 0x4) ? "  Selecteur LDT " : "  Selecteur GDT ");
			writeHex(serial, code & 0xFFF8);
		}
		break;
	}
}

extern "C" void exception_handler(struct exception_frame *frame) {
	SerialPort serial;
	ui32_t number = frame->number;
	/* Meme niveau de privilege : le CPU n'a empile ni SS ni ESP, la pile
	   au moment de la faute commencait donc juste apres EFLAGS */
	ui32_t esp = (ui32_t)(&frame->eflags + 1);

	asm volatile("cli");

	/* Le rapport est envoye sur le port serie (COM1) : il reste lisible
	   meme si le noyau est passe en mode graphique */
	serial.writeString("\n********************************************************************************\n");
	serial.writeString("                                 KERNEL PANIC\n");
	serial.writeString("********************************************************************************\n\n");

	serial.writeString("  Exception ");
	serial.writeNumber(number);
	serial.writeString(" : ");
	serial.writeString(number < EXCEPT_NUM ? exception_names[number] : "Inconnue");
	serial.writeString("\n  ");
	serial.writeString(number < EXCEPT_NUM ? exception_explanations[number] : "");
	serial.writeString("\n\n");

	serial.writeString("  Code d'erreur : ");
	writeHex(serial, frame->error_code);
	writeErrorCodeDetail(serial, number, frame->error_code);
	serial.writeString("\n");

	if (number == EXCEPT_PAGE_FAULT) {
		ui32_t cr2;
		asm volatile("movl %%cr2, %0" : "=r"(cr2));
		serial.writeString("  Adresse fautive (CR2) : ");
		writeHex(serial, cr2);
		serial.writeString("\n");
	}

	serial.writeString("\n  Instruction fautive : ");
	writeHex(serial, frame->eip);
	serial.writeString("  (gdb : list *");
	writeHex(serial, frame->eip);
	serial.writeString(")\n\n");

	serial.writeString("  Registres :\n    ");
	writeRegister(serial, "EAX", frame->eax);
	writeRegister(serial, "EBX", frame->ebx);
	writeRegister(serial, "ECX", frame->ecx);
	writeRegister(serial, "EDX", frame->edx);
	serial.writeString("\n    ");
	writeRegister(serial, "ESI", frame->esi);
	writeRegister(serial, "EDI", frame->edi);
	writeRegister(serial, "EBP", frame->ebp);
	writeRegister(serial, "ESP", esp);
	serial.writeString("\n    ");
	writeRegister(serial, "EIP", frame->eip);
	writeRegister(serial, " CS", frame->cs & 0xFFFF);
	writeRegister(serial, "EFL", frame->eflags);

	serial.writeString("\n\n  Le systeme est arrete. Redemarrez la machine.\n");

	/* Arret definitif du processeur */
	while (true)
		asm volatile("cli\n hlt");
}
