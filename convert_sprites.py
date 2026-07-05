# convert_sprites.py
import os
import sys

from PIL import Image

files = sorted(
    [f for f in os.listdir(".") if f.startswith("frame_") and f.endswith(".png")]
)

with open("sprites.h", "w") as out:
    out.write("#pragma once\n")
    out.write("#include <pgmspace.h>\n\n")
    out.write(f"#define FRAME_W 128\n")
    out.write(f"#define FRAME_H 160\n")
    out.write(f"#define FRAME_COUNT {len(files)}\n\n")

    names = []
    for fname in files:
        name = fname.replace(".png", "").replace("-", "_").upper()
        names.append(name)
        img = Image.open(fname).convert("RGB").resize((128, 160))
        pixels = list(img.getdata())

        out.write(f"const uint16_t {name}[] PROGMEM = {{\n")
        for i, (r, g, b) in enumerate(pixels):
            rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            out.write(f"0x{rgb565:04X},")
            if (i + 1) % 16 == 0:
                out.write("\n")
        out.write("\n};\n\n")

    # таблица указателей на все фреймы
    out.write("const uint16_t* const FRAMES[] PROGMEM = {\n")
    for n in names:
        out.write(f"  {n},\n")
    out.write("};\n")

print(f"Готово! {len(files)} фреймов → sprites.h")
