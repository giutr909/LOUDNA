# SPDX-License-Identifier: AGPL-3.0-or-later
"""Renders the LOUDNA icons (PNG and Windows ICO) from the logo geometry.

The geometry is the one of loudna.svg / loudna-icon.svg and theme::drawLogo:
change all three together. Needs Pillow and NumPy:  python make_icons.py
Writes, next to this script:
  loudna-icon-1024.png, loudna-icon-256.png  application icon (JUCE ICON_BIG / ICON_SMALL)
  loudna.ico                                 installer and uninstaller icon (16..256 px)
  loudna-logo-512.png                        logo without the tile (README, documents)
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ACCENT = (0x6A, 0x9F, 0xC8)
VALUE = (0xFF, 0xD2, 0x3F)
SS = 4  # supersampling

RING_R, RING_W = 0.40, 0.075
INNER_R, INNER_W = 0.21, 0.04
NEEDLE_DEG, SWEEP_DEG, NEEDLE_W = 45.0, 80.0, 0.075
HUB_R = 0.075


def point(cx, cy, d, degrees, radius):
    a = math.radians(degrees)
    return cx + math.sin(a) * radius * d, cy - math.cos(a) * radius * d


def draw_logo(img, box):
    """Draws the logo in box = (x, y, size) of an RGBA image."""
    x0, y0, d = box
    cx, cy = x0 + d / 2, y0 + d / 2
    w, h = img.size

    # Sweep: pie mask times a linear alpha gradient along the sweep.
    mask = Image.new("L", (w, h), 0)
    r = RING_R * d
    ImageDraw.Draw(mask).pieslice([cx - r, cy - r, cx + r, cy + r],
                                  NEEDLE_DEG - SWEEP_DEG - 90, NEEDLE_DEG - 90, fill=255)
    fx, fy = point(cx, cy, d, NEEDLE_DEG, RING_R * 0.7)
    tx, ty = point(cx, cy, d, NEEDLE_DEG - SWEEP_DEG, RING_R * 0.7)
    vx, vy = tx - fx, ty - fy
    length2 = vx * vx + vy * vy
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float32)
    t = ((xs - fx) * vx + (ys - fy) * vy) / length2
    grad = Image.fromarray((255 * 0.55 * np.clip(1.0 - t, 0.0, 1.0)).astype(np.uint8), "L")
    alpha = Image.composite(grad, Image.new("L", (w, h), 0), mask)
    layer = Image.new("RGBA", (w, h), ACCENT + (0,))
    layer.putalpha(alpha)
    img.alpha_composite(layer)

    draw = ImageDraw.Draw(img)

    def ring(radius, width, colour):
        rr = radius * d
        hw = width * d / 2
        draw.ellipse([cx - rr - hw, cy - rr - hw, cx + rr + hw, cy + rr + hw], outline=colour,
                     width=max(1, round(width * d)))

    inner = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    rr, hw = INNER_R * d, INNER_W * d / 2
    ImageDraw.Draw(inner).ellipse([cx - rr - hw, cy - rr - hw, cx + rr + hw, cy + rr + hw],
                                  outline=ACCENT + (140,), width=max(1, round(INNER_W * d)))
    img.alpha_composite(inner)
    ring(RING_R, RING_W, ACCENT + (255,))

    ex, ey = point(cx, cy, d, NEEDLE_DEG, RING_R)
    nw = NEEDLE_W * d
    draw.line([cx, cy, ex, ey], fill=VALUE + (255,), width=max(1, round(nw)))
    for (qx, qy) in ((ex, ey),):
        draw.ellipse([qx - nw / 2, qy - nw / 2, qx + nw / 2, qy + nw / 2], fill=VALUE + (255,))
    hr = HUB_R * d
    draw.ellipse([cx - hr, cy - hr, cx + hr, cy + hr], fill=VALUE + (255,))


def tile(size):
    """Application icon: logo on a dark rounded tile."""
    big = size * SS
    img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    t = np.linspace(0.0, 1.0, big, dtype=np.float32)[:, None, None]
    top = np.array([0x1D, 0x20, 0x26, 255], np.float32)
    bottom = np.array([0x0B, 0x0C, 0x0E, 255], np.float32)
    grad = Image.fromarray(np.repeat(top + (bottom - top) * t, big, axis=1).round().astype(np.uint8), "RGBA")
    mask = Image.new("L", (big, big), 0)
    inset = big * 0.01
    ImageDraw.Draw(mask).rounded_rectangle([inset, inset, big - inset, big - inset], radius=big * 0.22, fill=255)
    img.paste(grad, (0, 0), mask)
    ImageDraw.Draw(img).rounded_rectangle([inset, inset, big - inset, big - inset], radius=big * 0.22,
                                          outline=(255, 255, 255, 20), width=max(1, round(big * 0.015)))
    draw_logo(img, (big * 0.1, big * 0.1, big * 0.8))
    return img.resize((size, size), Image.LANCZOS)


def logo(size):
    big = size * SS
    img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw_logo(img, (0, 0, big))
    return img.resize((size, size), Image.LANCZOS)


if __name__ == "__main__":
    tile(1024).save(os.path.join(HERE, "loudna-icon-1024.png"))
    tile(256).save(os.path.join(HERE, "loudna-icon-256.png"))
    sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
    frames = [tile(s) for s in sizes]
    frames[-1].save(os.path.join(HERE, "loudna.ico"), sizes=[(s, s) for s in sizes], append_images=frames[:-1])
    logo(512).save(os.path.join(HERE, "loudna-logo-512.png"))
    print("icons written to", HERE)
