#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert RGB565 uint16_t icons in ATCwatch/images.h to LV_IMG_CF_ALPHA_1BIT.

LVGL v6 (D6Arduino) convention, verified against ATCwatch/arrows_motonav.h:
  - bit 1 (0xff) = transparent pixel
  - bit 0 (0x00) = drawn pixel (tinted at runtime via style.image.color)
  - MSB first within each byte (leftmost pixel is bit 7, 0x80)

In ATCwatch/images.h, app icons are dark lines (0x0000) on a white (0xffff)
background, so luminance is thresholded with:
  - Rec. 601 luminance: Y = 0.299 * R + 0.587 * G + 0.114 * B (0..255)
  - Default threshold: 128
  - Y < threshold  -> drawn pixel (bit 0)
  - Y >= threshold -> transparent (bit 1)
"""

import argparse
import re
import sys
from pathlib import Path


DEFAULT_THRESHOLD = 128


def rgb565_to_luminance(val: int) -> float:
    r = ((val >> 11) & 0x1F) * 255.0 / 31.0
    g = ((val >> 5) & 0x3F) * 255.0 / 63.0
    b = (val & 0x1F) * 255.0 / 31.0
    return 0.299 * r + 0.587 * g + 0.114 * b


def parse_rgb565_array(source: str, name: str) -> list[int]:
    pattern = rf"(?:static\s+)?const\s+uint16_t\s+{re.escape(name)}\s*\[\]\s*(?:PROGMEM\s*)?=\s*\{{([^}}]+)\}};"
    match = re.search(pattern, source)
    if not match:
        raise ValueError(f"Array '{name}' not found")
    return [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]+", match.group(1))]


def pack_1bit_alpha(pixels: list[int], width: int, height: int, threshold: int) -> bytes:
    if len(pixels) != width * height:
        raise ValueError(f"Expected {width * height} pixels ({width}x{height}), got {len(pixels)}")
    if width % 8 != 0:
        raise ValueError(f"Width {width} must be a multiple of 8")

    out = bytearray()
    row_bytes = width // 8
    for y in range(height):
        for xb in range(row_bytes):
            b = 0xFF  # start all transparent (bit 1)
            for bit in range(8):
                x = xb * 8 + bit
                lum = rgb565_to_luminance(pixels[y * width + x])
                if lum < threshold:
                    b &= ~(1 << (7 - bit))  # drawn pixel (bit 0)
            out.append(b)
    return bytes(out)


def format_c_array(name: str, data: bytes, width: int, height: int, threshold: int) -> str:
    row_bytes = width // 8
    lines = [
        f"// Converted from RGB565 with tools/convert_icons_1bit.py (threshold={threshold}, {width}x{height}, {len(data)} bytes)",
        f"const uint8_t {name}_1bit [] PROGMEM = {{",
    ]
    for i in range(0, len(data), row_bytes):
        chunk = ", ".join(f"0x{b:02x}" for b in data[i : i + row_bytes])
        lines.append(f"  {chunk},")
    lines.append("};")
    return "\n".join(lines)


def format_descriptor(dsc_name: str, array_name: str, width: int, height: int, size: int) -> str:
    return (
        f"const lv_img_dsc_t {dsc_name} = {{\n"
        f"  (lv_img_header_t){{LV_IMG_CF_ALPHA_1BIT, 0, 0, {width}, {height}}},\n"
        f"  {size},\n"
        f"  {array_name}_1bit\n"
        f"}};"
    )


def main() -> int:
    parser = argparse.ArgumentParser(description="Convert RGB565 icon arrays to LV_IMG_CF_ALPHA_1BIT.")
    parser.add_argument("input", type=Path, help="Path to ATCwatch/images.h")
    parser.add_argument("icon", help="Symbol name, e.g. symbolDebug")
    parser.add_argument("--size", type=int, default=72, help="Icon width and height (default: 72)")
    parser.add_argument("--threshold", type=int, default=DEFAULT_THRESHOLD, help="Luminance threshold (default: 128)")
    parser.add_argument("--dsc-name", default=None, help="Descriptor name (default: I<icon>)")
    args = parser.parse_args()

    source = args.input.read_text(encoding="utf-8")
    pixels = parse_rgb565_array(source, args.icon)
    data = pack_1bit_alpha(pixels, args.size, args.size, args.threshold)
    dsc_name = args.dsc_name or f"I{args.icon}"

    print(format_c_array(args.icon, data, args.size, args.size, args.threshold))
    print(format_descriptor(dsc_name, args.icon, args.size, args.size, len(data)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
