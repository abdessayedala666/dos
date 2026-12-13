#!/usr/bin/env python3
"""
sprite.py: Convert une image PNG en tableaux C pour les pilotes VGA et Bochs,
avec quantization automatique pour les modes autres que 'P',
et option de charger une palette externe JASC-PAL ou GIMP-GPL.

Usage:
    python3 sprite.py [-f FORMAT] [-p PALETTE_FILE] <image.png>

FORMAT (indexed8 par défaut) est le format de pixel du pilote utilisé :
  - indexed8  : pilote VGA (draw_sprite) et BochsScreen<Indexed8>
  - rgb555   : BochsScreen<RGB555>
  - rgb565   : BochsScreen<RGB565>
  - rgb888   : BochsScreen<RGB888>
  - xrgb8888 : BochsScreen<XRGB8888>

Génère :
  - #define SPRITE_WIDTH  <width>
  - #define SPRITE_HEIGHT <height>
  - en indexed8 : unsigned char palette_vga[256][3] = {{...}};
                 unsigned char sprite_data[SPRITE_WIDTH*SPRITE_HEIGHT] = {{...}};
  - sinon      : <FORMAT>::Pixel sprite_data[SPRITE_WIDTH*SPRITE_HEIGHT] = {{...}};

Les pilotes ne dessinent pas les pixels de valeur 0 : les pixels transparents
de l'image (alpha < 128) valent 0, et les pixels opaques ne valent jamais 0.
"""
import sys
import re
from PIL import Image
import argparse

def parse_jasc_pal(path):
    """Parse un fichier JASC-PAL (.pal) en liste de 256 tuples RGB."""
    with open(path, 'r') as f:
        lines = f.read().splitlines()
    # Format: JASC-PAL / version / 256 / R G B...
    header = lines[:3]
    count = int(header[2])
    data = []
    for line in lines[3:3+count]:
        parts = line.strip().split()
        if len(parts) >= 3:
            data.append(tuple(map(int, parts[:3])))
    # Complète si <256
    data += [(0,0,0)] * max(0, 256 - len(data))
    return data[:256]


def parse_gimp_gpl(path):
    """Parse un fichier GIMP-GPL (.gpl) en liste de 256 tuples RGB."""
    data = []
    with open(path, 'r') as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith('#') or re.match(r'GIMP Palette', line) or line.startswith('Name:') or line.startswith('Columns:'):
                continue
            parts = line.split()
            if len(parts) >= 3:
                data.append(tuple(map(int, parts[:3])))
    data += [(0,0,0)] * max(0, 256 - len(data))
    return data[:256]


def pixels(im):
    """Liste des pixels de l'image (getdata() est obsolète depuis Pillow 12)."""
    if hasattr(im, 'get_flattened_data'):
        return list(im.get_flattened_data())
    return list(im.getdata())


def rgb_to_vga(r, g, b):
    """Convertit RGB 8-bit (0–255) en VGA 6-bit (0–63)."""
    return (r * 63) // 255, (g * 63) // 255, (b * 63) // 255


def build_palette_image(palette):
    """Construit une image PIL mode 'P' 1x256 avec la palette donnée."""
    pal_img = Image.new('P', (1, 1))
    flat = []
    for (r,g,b) in palette:
        flat.extend([r, g, b])
    pal_img.putpalette(flat)
    return pal_img


# Formats RGB des pilotes : type C du pixel et conversion d'une couleur
# (mêmes formules que Format::rgb() dans drivers/BochsScreen.h)
FORMATS_RGB = {
    'rgb555':   ('RGB555',   lambda r, g, b: (r >> 3) << 10 | (g >> 3) << 5 | (b >> 3)),
    'rgb565':   ('RGB565',   lambda r, g, b: (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)),
    'rgb888':   ('RGB888',   lambda r, g, b: (b, g, r)),
    'xrgb8888': ('XRGB8888', lambda r, g, b: r << 16 | g << 8 | b),
}


def pixel_rgb_c(fmt, r, g, b):
    """Valeur C d'un pixel opaque dans un format RGB (jamais 0, réservé à la transparence)."""
    conv = FORMATS_RGB[fmt][1]
    v = conv(r, g, b)
    if v == 0 or v == (0, 0, 0):
        v = conv(0, 0, 8)  # noir très légèrement bleuté, le plus proche non transparent
    if fmt == 'rgb888':
        return "{%d, %d, %d}" % v
    return "0x%0*X" % (4 if fmt in ('rgb555', 'rgb565') else 8, v)


def png_to_c(path, external_palette=None,
             array_name="sprite_data",
             width_name="SPRITE_WIDTH",
             height_name="SPRITE_HEIGHT",
             palette_name="palette_vga",
             fmt="indexed8"):
    im = Image.open(path)
    # Pixels transparents (alpha < 128), mémorisés avant la quantization
    rgba = im.convert('RGBA')
    transparent = [a < 128 for (_, _, _, a) in pixels(rgba)]

    # Chargement et application de la palette externe si fournie
    if external_palette:
        # Parse JASC ou GIMP
        ext = external_palette.lower()
        if ext.endswith('.pal'):
            pal = parse_jasc_pal(external_palette)
        elif ext.endswith('.gpl'):
            pal = parse_gimp_gpl(external_palette)
        else:
            print(f"[!] Format de palette non supporté: {external_palette}", file=sys.stderr)
            sys.exit(1)
        # Quantize l'image sur cette palette
        pal_img = build_palette_image(pal)
        im = im.convert('RGB').quantize(palette=pal_img)
    elif fmt == 'indexed8':
        # Quantize en 255 couleurs automatiques : l'indice 0 reste réservé à la transparence
        print(f"[i] Mode actuel: {im.mode}. Conversion en 255 couleurs indexées via quantize...", file=sys.stderr)
        im = im.convert('RGB').quantize(colors=255)
        raw_pal = im.getpalette() or []
        raw_pal = raw_pal[:765] + [0] * max(0, 765 - len(raw_pal))
        pal = [(0, 0, 0)] + [(raw_pal[i], raw_pal[i+1], raw_pal[i+2]) for i in range(0, 765, 3)]
    else:
        # Formats RGB : pas de palette, on garde les couleurs de l'image
        im = im.convert('RGB')
        pal = None

    # Dimensions et données pixels
    w, h = im.size
    data = pixels(im)
    if fmt == 'indexed8' and not external_palette:
        data = [p + 1 for p in data]  # indices décalés : 0 = transparence

    # Génération du code C
    print(f"// Généré par sprite.py à partir de '{path}' (format {fmt})", file=sys.stdout)

    if fmt != 'indexed8':
        type_c = FORMATS_RGB[fmt][0]
        if external_palette:
            # couleurs de l'image ramenées à celles de la palette externe
            data = [pal[i] for i in data]
        print("#include <drivers/BochsScreen.h>\n", file=sys.stdout)
        print(f"#define {width_name}  {w}", file=sys.stdout)
        print(f"#define {height_name} {h}\n", file=sys.stdout)
        print(f"{type_c}::Pixel {array_name}[{width_name}*{height_name}] = {{", file=sys.stdout)
        for i, (r, g, b) in enumerate(data):
            sep = "," if i < len(data)-1 else ""
            end = "\n" if (i % 8 == 7) else " "
            v = "0" if transparent[i] else pixel_rgb_c(fmt, r, g, b)
            if fmt == 'rgb888' and transparent[i]:
                v = "{0, 0, 0}"
            sys.stdout.write(f"{v}{sep}{end}")
        print("};", file=sys.stdout)
        return

    if external_palette:
        # l'indice 0 est la transparence : les pixels opaques qui tombent sur 0
        # prennent la couleur la plus proche parmi les autres entrées
        r0, g0, b0 = pal[0]
        closest = min(range(1, 256), key=lambda i: (pal[i][0]-r0)**2 + (pal[i][1]-g0)**2 + (pal[i][2]-b0)**2)
        data = [closest if p == 0 else p for p in data]
    data = [0 if t else p for p, t in zip(data, transparent)]

    # Conversion en VGA 6-bit
    vga_pal = [rgb_to_vga(r, g, b) for (r, g, b) in pal]

    print(f"#define {width_name}  {w}", file=sys.stdout)
    print(f"#define {height_name} {h}\n", file=sys.stdout)

    # Palette VGA
    print(f"unsigned char {palette_name}[256][3] = {{", file=sys.stdout)
    for r, g, b in vga_pal:
        print(f"    {{{r}, {g}, {b}}},", file=sys.stdout)
    print("};\n", file=sys.stdout)

    # Sprite data
    print(f"unsigned char {array_name}[{width_name}*{height_name}] = {{", file=sys.stdout)
    for i, pix in enumerate(data):
        sep = "," if i < len(data)-1 else ""
        end = "\n" if (i % 16 == 15) else " "
        sys.stdout.write(f"{pix:3d}{sep}{end}")
    print("};", file=sys.stdout)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Convert PNG to C arrays for the VGA and Bochs drivers, with optional external palette.")
    parser.add_argument('-f', '--format', default='indexed8', choices=['indexed8'] + list(FORMATS_RGB),
                        help="Format de pixel : indexed8 (pilote VGA et BochsScreen<Indexed8>, par défaut), "
                             "rgb555, rgb565, rgb888 ou xrgb8888 (BochsScreen<RGB555>...)")
    parser.add_argument('-p', '--palette', help="Fichier de palette externe (.pal ou .gpl)")
    parser.add_argument('image', help="Chemin vers l'image PNG à convertir")
    args = parser.parse_args()
    png_to_c(args.image, external_palette=args.palette, fmt=args.format)
