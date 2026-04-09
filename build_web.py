#!/usr/bin/env python3
"""
Build script: inline CSS and JS into HTML files.
Source:  websources/   (edit here)
Output:  data/         (uploaded to ESP32 via LittleFS)
"""

import os
import re

SRC_DIR = os.path.join(os.path.dirname(__file__), "websources")
OUT_DIR = os.path.join(os.path.dirname(__file__), "data")

# Map of filename -> content, for files to inline
INLINE_CSS = {}
INLINE_JS  = {}

def load_assets():
    for fname in os.listdir(SRC_DIR):
        path = os.path.join(SRC_DIR, fname)
        if fname.endswith(".css"):
            with open(path, encoding="utf-8") as f:
                INLINE_CSS[fname] = f.read()
        elif fname.endswith(".js"):
            with open(path, encoding="utf-8") as f:
                INLINE_JS[fname] = f.read()

def inline_css(html):
    """Replace <link rel="stylesheet" href="..."> with <style> blocks."""
    def replace(m):
        href = m.group(1)
        fname = os.path.basename(href)
        if fname in INLINE_CSS:
            return f"<style>\n{INLINE_CSS[fname]}\n</style>"
        return m.group(0)  # leave unknown links untouched

    return re.sub(
        r'<link\s[^>]*rel=["\']stylesheet["\'][^>]*href=["\']([^"\']+)["\'][^>]*>',
        replace, html, flags=re.IGNORECASE
    )

def inline_js(html):
    """Replace <script src="..."></script> with <script> blocks."""
    def replace(m):
        src = m.group(1)
        fname = os.path.basename(src)
        if fname in INLINE_JS:
            return f"<script>\n{INLINE_JS[fname]}\n</script>"
        return m.group(0)  # leave unknown scripts untouched

    return re.sub(
        r'<script\s+src=["\']([^"\']+)["\'][^>]*>\s*</script>',
        replace, html, flags=re.IGNORECASE
    )

def build():
    os.makedirs(OUT_DIR, exist_ok=True)
    load_assets()

    html_files = [f for f in os.listdir(SRC_DIR) if f.endswith(".html")]

    for fname in html_files:
        src_path = os.path.join(SRC_DIR, fname)
        out_path = os.path.join(OUT_DIR, fname)

        with open(src_path, encoding="utf-8") as f:
            html = f.read()

        html = inline_css(html)
        html = inline_js(html)

        with open(out_path, "w", encoding="utf-8") as f:
            f.write(html)

        src_size = os.path.getsize(src_path)
        out_size = os.path.getsize(out_path)
        print(f"  {fname}: {src_size} B -> {out_size} B")

    print(f"\nDone. {len(html_files)} file(s) written to '{OUT_DIR}'")

if __name__ == "__main__":
    build()
