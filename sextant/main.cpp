#include <hal/multiboot.h>                                  // multiboot_info_t: information given by GRUB at boot
#include <drivers/Screen.h>                                 // text mode screen, used by the memory setup

// TP2: interrupts, timer, keyboard
#include <sextant/interruptions/idt.h>                      // idt_setup: interrupt descriptor table
#include <sextant/interruptions/irq.h>                      // irq_setup, irq_set_routine: hardware interrupts (PIC)
#include <sextant/interruptions/exception.h>                // exception_setup: CPU exceptions (kernel panic report)
#include <sextant/interruptions/handler/handler_tick.h>     // tickTock: timer handler counting ticks
#include <sextant/interruptions/handler/handler_keyboard.h> // handler_keyboard: keyboard handler filling key_pressed[]
#include <drivers/timer.h>                                  // Timer: i8254 programmable timer
// TP3: memory
#include <sextant/memory/memory.h>                          // mem_setup: heap used by operator new

// TP4: threads and scheduler
#include <sextant/scheduling/preemptive/thread.h>           // thread_subsystem_setup, sched_clk
#include <sextant/types.h>                                  // vaddr_t, size_t

#include <hal/pci.h>                                        // checkBus: finds the graphics card on the PCI bus

// [ADDED FOR OS PROJECT - FEATURE: Static Level]
#include <Applications/Platformer/Game.h>                   // game_main: entry point of our game

extern char __e_kernel;                                     // end of the kernel in memory (linker script): the heap starts here

extern vaddr_t bootstrap_stack_bottom;                      // start address of the boot stack (multiboot.S)
extern size_t bootstrap_stack_size;                         // size of the boot stack (multiboot.S)

extern "C" void Sextant_main(unsigned long magic, unsigned long addr){ // kernel entry, called by multiboot.S
	Screen screen;                                          // text mode screen object (needed by mem_setup)
	Timer timer;                                            // timer object to program the i8254

	idt_setup();                                            // install the interrupt descriptor table
	exception_setup();                                      // install the CPU exception handlers
	irq_setup();                                            // program the PIC (hardware interrupt controller)

	timer.i8254_set_frequency(1000);                        // timer interrupt (IRQ0) 1000 times per second
	irq_set_routine(IRQ_TIMER, tickTock);                   // temporary timer handler until the scheduler exists

	asm volatile("sti" ::: "memory");                       // allow interrupts on the CPU

	irq_set_routine(IRQ_KEYBOARD, handler_keyboard);        // keyboard interrupt (IRQ1) handler

	multiboot_info_t* mbi;                                  // pointer to the information given by GRUB
	mbi = (multiboot_info_t*)addr;                          // GRUB passes its address in 'addr'

	mem_setup(& __e_kernel,(mbi->mem_upper<<10) + (1<<20),&screen); // heap from the end of the kernel to the end of RAM

	screen.clearScreen(BLACK);                              // clear the text screen

	thread_subsystem_setup(bootstrap_stack_bottom,bootstrap_stack_size); // the running code becomes thread 0
	sched_subsystem_setup();                                // empty ready and waiting queues

	irq_set_routine(IRQ_TIMER, sched_clk);                  // timer now drives the preemptive scheduler

	checkBus(0);                                            // scan the PCI bus to find the video memory address

	// [ADDED FOR OS PROJECT - FEATURE: Static Level]
	game_main();                                            // start the game (never returns)
}
