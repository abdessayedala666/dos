#include "BochsScreen.h"

#include <hal/ioports.h>
#include <sextant/types.h>
#include <drivers/SerialPort.h>

ui8_t* BochsVBE::VRAM;

static bool reportError(const char *message) {
    SerialPort serial;
    serial.writeString("EcranBochs : ");
    serial.writeString(message);
    serial.writeString("\n");
    return false;
}

bool BochsVBE::setMode(ui16_t width, ui16_t height, ui16_t bpp, ui16_t bytesPerPixel) {
    if (VRAM == 0)
        return reportError("carte Bochs/QEMU non trouvee, appelez checkBus(0) avant init()");

    ui16_t id = readRegister(VBE_INDEX::ID);
    if (id < 0xB0C0 || id > 0xB0C5)
        return reportError("interface VBE non reconnue");

    // deux pages (double tampon) doivent tenir dans la memoire video
    ui32_t memory = (ui32_t)readRegister(VBE_INDEX::VIDEO_MEMORY_64K) << 16;
    if (memory != 0 && 2 * (ui32_t)width * height * bytesPerPixel > memory)
        return reportError("memoire video insuffisante pour ce mode avec double tampon");

    // disable card
    writeRegister(VBE_INDEX::ENABLE, VBE_DISPI_DISABLED);

    // set size & bit depth
    writeRegister(VBE_INDEX::XRES, width);
    writeRegister(VBE_INDEX::YRES, height);
    writeRegister(VBE_INDEX::BPP, bpp);

    // enable screen
    writeRegister(VBE_INDEX::ENABLE, VBE_DISPI_ENABLED | VBE_DISPI_LFB_ENABLED);

    // la carte corrige les valeurs qu'elle ne sait pas gerer : on verifie
    if (readRegister(VBE_INDEX::XRES) != width
        || readRegister(VBE_INDEX::YRES) != height
        || readRegister(VBE_INDEX::BPP) != bpp) {
        writeRegister(VBE_INDEX::ENABLE, VBE_DISPI_DISABLED);
        return reportError("mode (taille ou profondeur) refuse par la carte");
    }

    // set virtual width for double buffering
    writeRegister(VBE_INDEX::VIRT_WIDTH, width);
    writeRegister(VBE_INDEX::X_OFFSET, 0);
    writeRegister(VBE_INDEX::Y_OFFSET, 0);
    return true;
}

void BochsVBE::setDisplayStart(ui16_t y) {
    writeRegister(VBE_INDEX::Y_OFFSET, y);
}

void BochsVBE::loadPalette(ui8_t palette_vga[256][3]) {
    writeByte(0, 0x3C8);
    for (int i = 0; i < 256; ++i) {
        writeByte(palette_vga[i][0], 0x3C9);
        writeByte(palette_vga[i][1], 0x3C9);
        writeByte(palette_vga[i][2], 0x3C9);
    }
}

ui16_t BochsVBE::readRegister(VBE_INDEX id) {
    writeWord(id, VBE_DISPI_IOPORT_INDEX);
    return readWord(VBE_DISPI_IOPORT_DATA);
}

void BochsVBE::writeRegister(VBE_INDEX id, ui16_t value) {
    writeWord(id, VBE_DISPI_IOPORT_INDEX);
    writeWord(value, VBE_DISPI_IOPORT_DATA);
}
