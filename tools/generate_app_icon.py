"""Generate DrumKit Valley app icon concepts and Android mipmap assets.

Usage:
    python tools/generate_app_icon.py            # build concepts + preview
    python tools/generate_app_icon.py --install  # also replace Android launcher icons
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

S = 4          # supersampling factor for vector shapes
W = 1024       # logical icon size

ROOT = Path(__file__).resolve().parents[1]
OUT_DIR = ROOT / "assets" / "app_icon"
RES_DIR = ROOT / "app" / "android" / "app" / "src" / "main" / "res"

DENSITIES = {
    "mdpi": 48,
    "hdpi": 72,
    "xhdpi": 96,
    "xxhdpi": 144,
    "xxxhdpi": 192,
}

STORE_SIZES = (216, 512, 1024)


def sc(v: float) -> int:
    return int(round(v * S))


def bbox(cx: float, cy: float, rx: float, ry: float) -> tuple[int, int, int, int]:
    return (sc(cx - rx), sc(cy - ry), sc(cx + rx), sc(cy + ry))


def rgba(c: tuple[int, int, int] | tuple[int, int, int, int]) -> tuple[int, int, int, int]:
    if len(c) == 4:
        return c  # type: ignore[return-value]
    return (c[0], c[1], c[2], 255)


def make_bg(c1, c2, glows) -> Image.Image:
    """Diagonal linear gradient with soft radial glows, rendered at 1024."""
    yy, xx = np.mgrid[0:W, 0:W].astype(np.float32)
    t = (xx + yy) / (2.0 * (W - 1))
    a = np.array(c1, np.float32)
    b = np.array(c2, np.float32)
    arr = a[None, None, :] * (1 - t[..., None]) + b[None, None, :] * t[..., None]
    for cx, cy, radius, color, strength, power in glows:
        d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2) / radius
        w = np.clip(1 - d, 0, 1) ** power * strength
        arr = arr * (1 - w[..., None]) + np.array(color, np.float32) * w[..., None]
    arr = np.clip(arr, 0, 255).astype(np.uint8)
    return Image.fromarray(arr).convert("RGBA")


def new_layer() -> tuple[Image.Image, ImageDraw.ImageDraw]:
    layer = Image.new("RGBA", (W * S, W * S), (0, 0, 0, 0))
    return layer, ImageDraw.Draw(layer)


def cap_line(d, p1, p2, color, width: float) -> None:
    d.line([(sc(p1[0]), sc(p1[1])), (sc(p2[0]), sc(p2[1]))], fill=color, width=sc(width))
    r = width / 2
    for x, y in (p1, p2):
        d.ellipse(bbox(x, y, r, r), fill=color)


def arc_lines(d, cx, cy, radius, angle, width, color) -> None:
    """Draw symmetric sound arcs on both sides with rounded caps."""
    r_cap = width / 2
    for sign in (-1, 1):
        pts = []
        for deg in range(-angle, angle + 1):
            a = math.radians(deg)
            pts.append((sc(cx + sign * radius * math.cos(a)), sc(cy + radius * math.sin(a))))
        d.line(pts, fill=color, width=sc(width), joint="curve")
        for deg in (-angle, angle):
            a = math.radians(deg)
            d.ellipse(bbox(cx + sign * radius * math.cos(a), cy + radius * math.sin(a), r_cap, r_cap), fill=color)


def rounded_mask(radius: int) -> Image.Image:
    m = Image.new("L", (W * S, W * S), 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, W * S - 1, W * S - 1), radius=sc(radius), fill=255)
    return m.resize((W, W), Image.LANCZOS)


def compose(bg: Image.Image, layer: Image.Image, round_radius: int | None) -> Image.Image:
    shapes = layer.resize((W, W), Image.LANCZOS)
    img = Image.alpha_composite(bg, shapes)
    if round_radius:
        img.putalpha(rounded_mask(round_radius))
    return img


# ---------------------------------------------------------------- concepts


def option_a(round_radius: int | None = 224) -> Image.Image:
    """Classic drum + crossed drumsticks + sound arcs. (Recommended)"""
    bg = make_bg(
        (0x6E, 0x5B, 0xFF),
        (0x1C, 0x11, 0x45),
        [
            (300, 190, 620, (255, 255, 255), 0.18, 2.2),
            (760, 820, 560, (0x39, 0xE0, 0xFF), 0.10, 2.0),
        ],
    )
    layer, d = new_layer()
    white = rgba((255, 255, 255))
    # Soft ground shadow for depth
    d.ellipse(bbox(512, 706, 168, 26), fill=(0x0E, 0x08, 0x2A, 70))
    # Sound arcs first (behind drum and sticks)
    cyan = rgba((0x46, 0xE5, 0xFF))
    arc_lines(d, 512, 540, 330, 33, 34, cyan)
    arc_lines(d, 512, 540, 408, 33, 34, cyan)
    # Drum body (side view cylinder)
    d.ellipse(bbox(512, 632, 206, 74), fill=rgba((0xB9, 0xA9, 0xFF)))
    d.rectangle((sc(306), sc(420), sc(718), sc(632)), fill=white)
    # Side lugs (tension hardware tabs)
    lug = rgba((0xC9, 0xBC, 0xFF))
    for x in (296, 712):
        d.rounded_rectangle((sc(x), sc(496), sc(x + 16), sc(560)), radius=sc(8), fill=lug)
    # Drum head on top
    d.ellipse(bbox(512, 420, 206, 68), fill=rgba((0xE4, 0xDB, 0xFF)), outline=white, width=sc(12))
    # Crossed drumsticks in front
    stick = rgba((0xF3, 0xEE, 0xFF))
    cap_line(d, (300, 200), (640, 430), stick, 46)
    cap_line(d, (724, 200), (384, 430), stick, 46)
    return compose(bg, layer, round_radius)


def option_b(round_radius: int | None = 224) -> Image.Image:
    """Front-facing drum head with waveform + sound arcs."""
    bg = make_bg(
        (0x7B, 0x4D, 0xFF),
        (0x16, 0x0C, 0x3D),
        [
            (320, 180, 640, (255, 255, 255), 0.16, 2.2),
            (720, 860, 560, (0x4C, 0xE6, 0xFF), 0.10, 2.0),
        ],
    )
    layer, d = new_layer()
    cx, cy, r = 512, 522, 296
    cyan = rgba((0x46, 0xE5, 0xFF))
    arc_lines(d, cx, cy, 366, 33, 32, cyan)
    arc_lines(d, cx, cy, 446, 33, 32, cyan)
    # Drum head rings
    d.ellipse(bbox(cx, cy, r, r), fill=rgba((255, 255, 255)))
    d.ellipse(bbox(cx, cy, r - 34, r - 34), fill=rgba((0xDD, 0xD2, 0xFF)))
    d.ellipse(bbox(cx, cy, r - 58, r - 58), fill=rgba((0xFA, 0xF8, 0xFF)))
    # Waveform inside drum head
    wave = [(332, 548), (404, 548), (442, 474), (512, 640), (582, 468), (620, 548), (692, 548)]
    purple = rgba((0x33, 0x22, 0x9B))
    d.line([(sc(x), sc(y)) for x, y in wave], fill=purple, width=sc(46), joint="curve")
    for x, y in (wave[0], wave[-1]):
        d.ellipse(bbox(x, y, 23, 23), fill=purple)
    return compose(bg, layer, round_radius)


def option_c(round_radius: int | None = 224) -> Image.Image:
    """Electronic drum pad with strike burst. Minimal, tech-forward."""
    bg = make_bg(
        (0x2B, 0x21, 0x6E),
        (0x0F, 0x0A, 0x2B),
        [
            (340, 200, 640, (0x6C, 0x5A, 0xFF), 0.30, 2.2),
            (720, 840, 600, (0x46, 0xE5, 0xFF), 0.14, 2.0),
        ],
    )
    layer, d = new_layer()
    # Drum pad (rounded square)
    pad = rgba((0xF7, 0xF5, 0xFF))
    d.rounded_rectangle((sc(292), sc(292), sc(732), sc(732)), radius=sc(96), fill=pad)
    # Inner hit zone ring
    cyan = rgba((0x46, 0xE5, 0xFF))
    d.ellipse(bbox(512, 512, 138, 138), outline=cyan, width=sc(30))
    d.ellipse(bbox(512, 512, 62, 62), fill=cyan)
    # Strike burst (orange spark) top-right of pad
    orange = rgba((0xFF, 0x9F, 0x43))
    bx, by = 690, 330
    for deg in range(0, 360, 45):
        a = math.radians(deg)
        inner, outer = 26, 58
        d.line(
            [(sc(bx + inner * math.cos(a)), sc(by + inner * math.sin(a))),
             (sc(bx + outer * math.cos(a)), sc(by + outer * math.sin(a)))],
            fill=orange,
            width=sc(20),
        )
        for rr in (inner, outer):
            d.ellipse(bbox(bx + rr * math.cos(a), by + rr * math.sin(a), 10, 10), fill=orange)
    # Small dot center white
    d.ellipse(bbox(512, 512, 22, 22), fill=rgba((255, 255, 255)))
    return compose(bg, layer, round_radius)


CONCEPTS = {
    "a": ("A · 鼓与鼓槌", option_a),
    "b": ("B · 鼓面波形", option_b),
    "c": ("C · 电子鼓垫", option_c),
}


# ---------------------------------------------------------------- export


def downsize(img: Image.Image, size: int) -> Image.Image:
    return img.resize((size, size), Image.LANCZOS)


def build_preview(imgs: dict[str, Image.Image]) -> Image.Image:
    tile = 300
    pad = 44
    width = pad * 2 + tile * 3 + pad * 2
    height = 540
    canvas = Image.new("RGBA", (width, height), (0xF3, 0xF1, 0xFA, 255))
    draw = ImageDraw.Draw(canvas)
    try:
        font = ImageFont.truetype("msyh.ttc", 22)
        small_font = ImageFont.truetype("msyh.ttc", 14)
    except OSError:
        try:
            font = ImageFont.truetype("segoeui.ttf", 22)
            small_font = ImageFont.truetype("segoeui.ttf", 14)
        except OSError:
            font = ImageFont.load_default()
            small_font = font
    for i, key in enumerate(("a", "b", "c")):
        x = pad + i * (tile + pad)
        big = downsize(imgs[key], tile)
        canvas.alpha_composite(big, (x, 40))
        label = CONCEPTS[key][0]
        draw.text((x + 2, 40 + tile + 18), label, fill=(0x2B, 0x21, 0x6E), font=font)
        # small-size check row
        for j, s in enumerate((72, 48, 32)):
            sm = downsize(imgs[key], s)
            canvas.alpha_composite(sm, (x + 2 + j * 92, 40 + tile + 64))
        draw.text((x + 2, 40 + tile + 152), "实际尺寸: 72 / 48 / 32 px", fill=(0x6B, 0x64, 0x8A), font=small_font)
    return canvas.convert("RGB")


def export_concepts(install: bool, concept: str = "a") -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    imgs: dict[str, Image.Image] = {}
    for key, (_label, fn) in CONCEPTS.items():
        rounded = fn(round_radius=224)
        square = fn(round_radius=None)
        imgs[key] = rounded
        rounded.save(OUT_DIR / f"concept_{key}_1024.png")
        downsize(rounded, 512).save(OUT_DIR / f"concept_{key}_512.png")
        downsize(rounded, 216).save(OUT_DIR / f"concept_{key}_216.png")
        square.save(OUT_DIR / f"concept_{key}_square_1024.png")

    preview = build_preview(imgs)
    preview.save(OUT_DIR / "concepts_preview.png")

    if install:
        selected = CONCEPTS[concept][1]
        chosen = selected(round_radius=None)
        chosen_r = selected(round_radius=224)
        for name, size in DENSITIES.items():
            p = RES_DIR / f"mipmap-{name}" / "ic_launcher.png"
            downsize(chosen, size).save(p, format="PNG")
            print(f"installed {p.relative_to(ROOT)} ({size}px)")
        for size in STORE_SIZES:
            downsize(chosen_r, size).save(OUT_DIR / f"icon_{size}.png")
            downsize(chosen, size).save(OUT_DIR / f"icon_{size}_square.png")
        print(f"installed store icons in {OUT_DIR.relative_to(ROOT)}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate DrumKit Valley app icons")
    parser.add_argument("--install", action="store_true", help="replace Android launcher mipmaps with the chosen concept")
    parser.add_argument("--concept", default="a", choices=sorted(CONCEPTS), help="concept to install (default: a)")
    args = parser.parse_args()
    export_concepts(install=args.install, concept=args.concept)


if __name__ == "__main__":
    main()
