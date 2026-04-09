#!/usr/bin/env python3
"""
crop.py — Crop PNG images in this folder.
Removes 180 px from the top and 300 px from the bottom.

Usage:
  python crop.py <filename>   crop a single file
  python crop.py              crop all PNG files in the folder
"""

import os
import sys
from PIL import Image

TOP    = 180
BOTTOM = 300

folder = os.path.dirname(os.path.abspath(__file__))

if len(sys.argv) > 1:
    files = [sys.argv[1]]
else:
    files = [f for f in os.listdir(folder) if f.lower().endswith(".png")]

for fname in files:
    path = os.path.join(folder, fname)
    if not os.path.exists(path):
        print(f"  ERROR: file not found: {fname}")
        continue
    img  = Image.open(path)
    w, h = img.size
    new_h = h - TOP - BOTTOM
    if new_h <= 0:
        print(f"  SKIP {fname}: height {h} too small to crop")
        continue
    img.crop((0, TOP, w, h - BOTTOM)).save(path)
    print(f"  {fname}: {w}x{h} -> {w}x{new_h}")
