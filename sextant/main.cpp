#include <hal/multiboot.h>
#include <drivers/Screen.h>

// TP2
#include <sextant/interruptions/idt.h>
#include <sextant/interruptions/irq.h>
#include <sextant/interruptions/exception.h>
#include <sextant/interruptions/handler/handler_tick.h>
#include <sextant/interruptions/handler/handler_keyboard.h>
#include <drivers/timer.h>
// TP3
#include <sextant/memory/memory.h>

// TP4
#include <sextant/scheduling/preemptive/thread.h>
#include <sextant/types.h>

#include <hal/pci.h>

#include <Applications/Platformer/Game.h>

extern char __e_kernel;

extern vaddr_t bootstrap_stack_bottom; //Adresse de début de la pile d'exécution
extern size_t bootstrap_stack_size;//Taille de la pile d'exécution

extern "C" void Sextant_main(unsigned long magic, unsigned long addr){
	Screen screen;
	Timer timer;

	idt_setup();
	exception_setup();
	irq_setup();
	//Initialisation de la frequence de l'horloge

	timer.i8254_set_frequency(1000);
	irq_set_routine(IRQ_TIMER, tickTock);

	asm volatile("sti" ::: "memory");//Autorise les interruptions

	irq_set_routine(IRQ_KEYBOARD, handler_keyboard);

	multiboot_info_t* mbi;
	mbi = (multiboot_info_t*)addr;

	mem_setup(& __e_kernel,(mbi->mem_upper<<10) + (1<<20),&screen);

	screen.clearScreen(BLACK);

	thread_subsystem_setup(bootstrap_stack_bottom,bootstrap_stack_size);
	sched_subsystem_setup();

	irq_set_routine(IRQ_TIMER, sched_clk);

	// initialize pci bus to detect GPU address
	checkBus(0);

	game_main();
}
