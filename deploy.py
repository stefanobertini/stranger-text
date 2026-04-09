#!/usr/bin/env python3
"""
deploy.py — Full build and deploy for stranger_things_lights.

Steps:
  1. Build web assets (build_web.py → data/)
  2. Compile Arduino sketch
  3. Upload sketch to ESP32
  4. Package data/ as LittleFS image
  5. Upload LittleFS image to ESP32

Edit the CONFIG section below before first use.
"""

import csv
import os
import subprocess
import sys
import tempfile

# ─── CONFIG ──────────────────────────────────────────────────────────────────
PORT             = "COM6"           # Serial port of the ESP32
FQBN             = "esp32:esp32:esp32c3"
PARTITION_SCHEME = "default"        # Must match the Arduino IDE "Partition Scheme" setting
BAUD_UPLOAD      = 921600

# Chip name passed to esptool --chip. Must match the physical chip:
#   esp32, esp32s2, esp32s3, esp32c3, esp32c6, esp32h2 ...
CHIP             = "esp32c3"
# ─────────────────────────────────────────────────────────────────────────────

HERE        = os.path.dirname(os.path.abspath(__file__))
DATA_DIR    = os.path.join(HERE, "data")
BUILD_DIR   = os.path.join(HERE, "build")

ARDUINO15   = os.path.expandvars(r"%LOCALAPPDATA%\Arduino15")
ESP32_HW    = os.path.join(ARDUINO15, "packages", "esp32", "hardware", "esp32")
ESP32_TOOLS = os.path.join(ARDUINO15, "packages", "esp32", "tools")


def find_latest(base: str) -> str:
    """Return the subdirectory with the highest version name."""
    dirs = [e.path for e in os.scandir(base) if e.is_dir()]
    if not dirs:
        raise FileNotFoundError(f"No subdirectories found in: {base}")
    return max(dirs)


def resolve_tools():
    esp32_ver    = find_latest(ESP32_HW)
    esptool_dir  = find_latest(os.path.join(ESP32_TOOLS, "esptool_py"))
    mkfs_dir     = find_latest(os.path.join(ESP32_TOOLS, "mklittlefs"))
    return (
        os.path.join(esptool_dir, "esptool.exe"),
        os.path.join(mkfs_dir,    "mklittlefs.exe"),
        os.path.join(esp32_ver,   "tools", "partitions"),
    )


def get_partition_info(partitions_dir: str, scheme: str):
    """Parse partition CSV → (offset, size) of the spiffs/littlefs partition."""
    csv_path = os.path.join(partitions_dir, f"{scheme}.csv")
    if not os.path.exists(csv_path):
        raise FileNotFoundError(f"Partition file not found: {csv_path}")
    with open(csv_path, newline="") as f:
        for row in csv.reader(line for line in f if not line.strip().startswith("#")):
            if len(row) >= 5 and row[2].strip() in ("spiffs", "littlefs"):
                return int(row[3].strip(), 16), int(row[4].strip(), 16)
    raise ValueError(f"No spiffs/littlefs partition in {csv_path}")


def run(cmd: list):
    print(f"  $ {' '.join(str(c) for c in cmd)}")
    rc = subprocess.run(cmd).returncode
    if rc != 0:
        print(f"\n[ERROR] Command failed with exit code {rc}")
        sys.exit(rc)


def step(n: int, total: int, title: str):
    print(f"\n{'─' * 60}")
    print(f"  {n}/{total}  {title}")
    print(f"{'─' * 60}")


def main():
    esptool, mklittlefs, partitions_dir = resolve_tools()
    os.makedirs(BUILD_DIR, exist_ok=True)

    # 1 — Build web assets
    step(1, 5, "Build web assets")
    run([sys.executable, os.path.join(HERE, "build_web.py")])

    # 2 — Compile sketch
    step(2, 5, "Compile sketch")
    run([
        "arduino-cli", "compile",
        "--fqbn", FQBN,
        "--board-options", f"PartitionScheme={PARTITION_SCHEME}",
        "--output-dir", BUILD_DIR,
        "--log",
        HERE,
    ])

    # 3 — Upload sketch
    step(3, 5, "Upload sketch")
    run([
        "arduino-cli", "upload",
        "--fqbn", FQBN,
        "--port", PORT,
        "--input-dir", BUILD_DIR,
        HERE,
    ])

    # 4 — Build LittleFS image
    step(4, 5, "Build LittleFS image")
    fs_offset, fs_size = get_partition_info(partitions_dir, PARTITION_SCHEME)
    print(f"  Partition offset=0x{fs_offset:X}  size=0x{fs_size:X} ({fs_size // 1024} KB)")
    fs_image = os.path.join(BUILD_DIR, "littlefs.bin")
    run([
        mklittlefs,
        "-c", DATA_DIR,
        "-b", "4096",
        "-p", "256",
        "-s", str(fs_size),
        fs_image,
    ])

    # 5 — Upload LittleFS image
    step(5, 5, "Upload LittleFS image")
    run([
        esptool,
        "--chip", CHIP,
        "--port", PORT,
        "--baud", str(BAUD_UPLOAD),
        "write_flash",
        hex(fs_offset),
        fs_image,
    ])

    print(f"\n{'═' * 60}")
    print("  Deploy completed successfully.")
    print(f"{'═' * 60}\n")


if __name__ == "__main__":
    main()
