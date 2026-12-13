# How to build and launch the game

The game runs inside the Sextant kernel. You compile the kernel with `make`, then QEMU (a PC emulator) boots it.

## 1. Install the tools (once)

You need a Linux machine, or WSL on Windows, with:

- `g++` and `ld` (the kernel is compiled for 32-bit x86 with `-m32`)
- `make`
- `qemu-system-i386`

On Ubuntu / Debian / WSL:

```bash
sudo apt install g++ make qemu-system-x86
```

If compiling stops with an error about `-m32`, also install `g++-multilib`.

The repository also has a ready-made dev container (`.devcontainer/`). In VS Code, "Reopen in Container" installs everything for you.

## 2. Get the code

```bash
git clone https://github.com/abdessayedala666/dos.git
cd dos
```

## 3. Build and launch

```bash
make run_gui
```

This compiles the kernel to `build/boot/sextant.elf` and opens a QEMU window. GRUB starts, loads the kernel, and the game appears after a few seconds.

Other commands:

| Command        | What it does                                                        |
|----------------|---------------------------------------------------------------------|
| `make`         | build only                                                          |
| `make run_gui` | build, then launch in a QEMU window                                 |
| `make run`     | build, then launch inside the terminal (no window, no graphics)     |
| `make clean`   | delete the compiled files                                           |

Run `make clean` before `make` whenever you change a `.h` file. The Makefile does not track headers, so files that include the header would not be recompiled otherwise.

## 4. Play

| Key           | Action                                    |
|---------------|-------------------------------------------|
| Q / D         | walk left / right                         |
| Z             | climb a ladder (or jump when not on one)  |
| S             | go down a ladder                          |
| Space         | jump                                      |
| Enter         | restart after "YOU LOSE" or "RED WINS"    |

Reach the green door before the red rival, and jump over the balls thrown by the purple portal.

The game reads key positions as on an AZERTY keyboard. On a QWERTY keyboard, the same keys are W / A / S / D.

## 5. Debug messages (optional)

The game prints a few messages to the serial port, for example "game: player hit by a ball". In the QEMU window, open **View > serial0** to read them.

## Troubleshooting

- **No QEMU window on WSL:** you need WSLg (Windows 11, or Windows 10 with a recent WSL). Use `make run` meanwhile.
- **"graphics mode unavailable"** on serial0: QEMU was started without its default graphics card. Use the `make` commands above, which set QEMU up correctly.
- **The build fails after a pull:** run `make clean`, then `make run_gui`.
