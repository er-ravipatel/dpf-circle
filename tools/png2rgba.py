#!/usr/bin/env python3
import sys
from PIL import Image
import struct

def convert(path):
    img = Image.open(path)
    img = img.resize((800, 480), Image.Resampling.LANCZOS)
    img = img.convert('RGBA')
    
    out_path = path + ".rgba"
    with open(out_path, "wb") as f:
        # Write raw bytes: R, G, B, A order?
        # Circle framebuffer is usually BGRA or RGBA depending on config.
        # We'll assume RGBA for now, or match what we did in loader.
        # Loader: (a << 24) | (b << 16) | (g << 8) | r
        # This means memory is R, G, B, A (Little Endian u32)
        f.write(img.tobytes())
    print(f"Converted {path} -> {out_path}")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: png2rgba.py <image>")
        sys.exit(1)
    
    for p in sys.argv[1:]:
        convert(p)
