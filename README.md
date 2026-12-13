# VGA Integration

In this zip file you will find two VGA drivers you can use for your project.
The first one (`drivers/vga.cpp` and `drivers/vga.h`), will permit to switch to [VGA mode](https://en.wikipedia.org/wiki/Mode_13h) (320x200, 256 colors), set a palette and plot imported sprites.
The second one, the Bochs driver (`BochsScreen` class template in `drivers/BochsScreen.h`), enables a more powerful [graphic backend](https://wiki.osdev.org/Bochs_VBE_Extensions) with configurable screen size and color depth (from 8 bits per pixel to 32). 8 bit depth use the same palette logic as the VGA driver, 15 bits and more give you access to direct RGB color.

If you plan to use 4 or 8 bits palettes the next sections are the same between the two drivers.

## Palette array integration

Palette is the way to set custom colors in mode. For VGA each of the 256 colors can be set to a given 0-63 value (6 bits) for RGB, thus summing up to 262144 potential colors. Using the right palette is mandatory to draw faithfully a sprite. It can be changed at runtime.

The example palette `palette_vga` in [sprite.cpp](sextant/sprite.cpp) is provided ([atari-8-bit-family-gtia.pal](support/vga/atari-8-bit-family-gtia.pal) file) but of course you can change it.

```bash
python support/vga/palette.py support/vga/atari-8-bit-family-gtia.pal
```

Then integrate the generated array in your code, and use the function `set_palette_vga()` (VGA driver) or the `set_palette()` method of `BochsScreen` (Bochs driver).

## Sprite array integration (with palette)

Sprites are included as arrays of pixels, of the size of the sprite (ex: 32x32). 
The [sprite.py](support/vga/sprite.py) script permits to generate the needed array (and potentially palette) from a PNG file (only). 
Its `-f` option gives the pixel format of the driver you use: `indexed8` (default) for the VGA driver and `BochsScreen<Indexed8>` (an `unsigned char` array and a palette), or `rgb555`, `rgb565`, `rgb888` and `xrgb8888` for `BochsScreen<RGB555>`... (an array of the `Pixel` type of the format, no palette). 
It is adviced to use a given palette (as each sprite will share it on the same screen). Origin colors will be quantized at best to 

```bash
python support/vga/sprite.py file.png -p support/vga/atari-8-bit-family-gtia.pal # if you are using this palette in your code
python support/vga/sprite.py -f xrgb8888 file.png # for BochsScreen<XRGB8888>
```

Then, include the generated array in your code and use `draw_sprite()` (VGA driver) or the `plot_sprite()` method of `BochsScreen` (Bochs driver) with it.

## Usage in code

Include [vga.h](drivers/vga.h) and [sprite.h](sextant/sprite.h)
Copy the necessary arrays for palette and sprites.

Use the following code (for instance on key pressed): 
```cpp
set_vga_mode13(); // set VGA mode
set_palette_vga(palette_vga); // set to given palette
clear_vga_screen(0); // put the color 0 on each pixel
plot_square(50, 50, 25, 4); // plot a square of 25 width at 50,50 of color 4
draw_sprite(sprite_door_data, 32, 32, 100,100); // draw the 32x32 sprite at 100,100
```

For the Bochs driver, the color depth is chosen at compile time with the pixel format given to the `BochsScreen` template:

| Format | Depth | Color of a pixel (`Pixel` type) |
|--------|-------|---------------------------------|
| `Indexed8` | 8 bits | index in the palette (`ui8_t`) |
| `RGB555` | 15 bits | `RGB555::rgb(r, g, b)` |
| `RGB565` | 16 bits | `RGB565::rgb(r, g, b)` |
| `RGB888` | 24 bits | `RGB888::rgb(r, g, b)` |
| `XRGB8888` | 32 bits | `XRGB8888::rgb(r, g, b)` |

The `r`, `g` and `b` components always go from 0 to 255. As the format is known at compile time, drawing functions have no test on the color depth and are much faster. Converting a color once with `rgb()` and reusing the `Pixel` is faster than passing `r, g, b` to each call.

Some functions only exist for some formats: `set_palette()` and `plot_palette()` for `Indexed8`, and the variants taking `r, g, b` for the RGB formats. Using them with another format is a compilation error that explains the problem.

`init()` returns `false` if the graphic mode cannot be used (`checkBus(0)` not called, size or depth refused by the card, not enough video memory); the reason is written on the serial port (see [Kernel panics](#kernel-panics) to read it).

Drawing is done in a hidden page: call `swapBuffer()` after each frame to display it.

For the 8 bits mode use the following snippet:

```c
// add these includes
#include <hal/pci.h>
#include <drivers/BochsScreen.h>

#include <sextant/sprite.h>

extern "C" void Sextant_main(unsigned long magic, unsigned long addr){
    // scan PCI bus to find VRAM address
    checkBus(0);

    BochsScreen<Indexed8> vga(640, 400);

    if (!vga.init())
        return; // the reason is written on the serial port
    vga.clear(0);

    // only available in 8 bits mode
    vga.set_palette(palette_vga);
    vga.plot_palette(0, 0, 25);

	int offset = 0;
	while (true) {
		vga.clear(1);
		vga.plot_sprite(sprite_data, SPRITE_WIDTH, SPRITE_HEIGHT, offset, 200);
		offset = (offset+1) % (640);
		vga.swapBuffer(); // call this after you finish drawing your frame to display it, it avoids screen tearing
	}
}
```

### RGB access with Bochs driver

The Bochs drivers allows you to have more than 256 colors and choose custom resolution for your screen.

Here is a example that initializes the screen in 32 bits color depth and plays a simple animation using the `paint(x, y, r, g, b)` method.
Sprites work in every format with `plot_sprite()`, as long as their pixels use the `Pixel` type of the format (for instance `XRGB8888::Pixel` for 32 bits).

```c
#include <hal/multiboot.h>
#include <hal/pci.h>
#include <drivers/BochsScreen.h>

#include <sextant/sprite.h>


extern "C" void Sextant_main(unsigned long magic, unsigned long addr){
	// scan PCI bus to find VRAM address
	checkBus(0);
	BochsScreen<XRGB8888> vga(640, 400);

	vga.init();
	
	ui8_t offset = 0;
	while(true) {
		
		for (int y = 0; y < vga.getHeight(); y++) {
			for (int x = 0; x < vga.getWidth(); x++) {
				vga.paint(x, y, 
					(~x << y%3) + offset & y, 
					~offset * (x & ~y), 
					offset | (~y < 2 - x % 16));
			}
		}
		vga.swapBuffer();
		++offset;
	}
}
```

### "Transparent" color

Both drivers do not draw the pixels of value 0: index 0 in 8 bits, black in the RGB formats. For the Bochs driver, the last parameter of `plot_sprite` lets you choose another transparent value.

`sprite.py` takes care of it: the transparent pixels of the PNG (alpha < 128) get the value 0, and the opaque pixels never do (index 0 of the palette is kept for transparency, and opaque black becomes a very dark blue in the RGB formats).

## Kernel panics

If the CPU raises an exception (division by zero, invalid opcode, page fault, general protection fault...), the kernel no longer reboots: it sends a kernel panic report on the serial port (COM1) and stops. The serial port is used because it stays readable when the screen is in a VGA or Bochs graphics mode.

The report gives the name of the exception, the faulting instruction address (EIP) and the registers. To find the faulting line, use `list *0x...` with the EIP value in `gdb`, or `addr2line -e build/boot/sextant.elf 0x...`.

To read the serial port in QEMU:

* with `make run_gui`, choose View > serial0 in the QEMU window (or press Ctrl+Alt+3);
* with `make run` (curses), press Alt+3 (or Esc then 3) to switch to the serial console, and Alt+1 to go back;
* or add `-serial stdio` (GUI) or `-serial file:serial.log` to the QEMU options in the Makefile.

The `SerialPort` driver can also be used to print your own debug messages: `writeString()`, `writeChar()`, `writeBase()` and `writeNumber()` work like the `Screen` methods `printString()`, `printChar()`, `printBase()` and `printNumber()`.

## Additional resources

[Palettes](https://lospec.com/palette-list)
[Pixel editor](https://apps.lospec.com/pixel-editor)
[Free sprites](https://itch.io/game-assets/free)