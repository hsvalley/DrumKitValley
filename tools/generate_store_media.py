"""Generate store-ready marketing screenshots and promo videos.

Inputs:
  assets/app_screenshots/raw/*.png   (real Flutter UI renders, 1080x2340)
  assets/app_icon/icon_512.png       (app icon)

Outputs:
  assets/app_screenshots/store/*.png             1080x1920 branded screenshots
  assets/app_video/scenes/*.png                  frames used for the videos
  assets/app_video/drumkit_valley_preview_portrait.mp4   1080x1920
  assets/app_video/drumkit_valley_preview_landscape.mp4  1920x1080
  assets/app_video/preview_audio.wav             synthesized drum groove
"""

from __future__ import annotations

import math
import subprocess
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[1]
RAW_DIR = ROOT / "assets" / "app_screenshots" / "raw"
STORE_DIR = ROOT / "assets" / "app_screenshots" / "store"
VIDEO_DIR = ROOT / "assets" / "app_video"
SCENE_DIR = VIDEO_DIR / "scenes"
ICON_PATH = ROOT / "assets" / "app_icon" / "icon_512.png"

FONT_BOLD = r"C:\Windows\Fonts\Dengb.ttf"
FONT_REGULAR = r"C:\Windows\Fonts\Deng.ttf"

ACCENT = (0x46, 0xE5, 0xFF)
SOFT = (0xDC, 0xD4, 0xFF)
WHITE = (255, 255, 255)

# Scene definitions, in playback order. `title` has two lines.
SCENES = [
    dict(kind="intro"),
    dict(
        img="02_home_connected.png",
        title=("无线掌控", "你的节奏"),
        sub="设备管理 · 音色选择 · 主音量，一个 App 全搞定",
    ),
    dict(
        img="03_device_list.png",
        title=("每个鼓垫", "一目了然"),
        sub="电量、信号与配置状态，一眼掌握",
    ),
    dict(
        img="04_device_edit.png",
        title=("精细调节", "每个鼓点"),
        sub="绑定鼓类型，独立设置音量与灵敏度",
    ),
    dict(
        img="05_sound_select.png",
        title=("三套音色", "一键切换"),
        sub="Rock · Jazz · Electronic 随心切换",
    ),
    dict(
        img="06_settings.png",
        title=("顺手的设置", "透明的隐私"),
        sub="主音量控制，隐私政策应用内可查",
    ),
    dict(
        img="01_home_connect.png",
        title=("轻松连接", "即刻开打"),
        sub="连接 DrumKitValley WiFi，一键开始控制",
    ),
    dict(kind="outro"),
]


# ---------------------------------------------------------------- helpers


def font(size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(FONT_BOLD if bold else FONT_REGULAR, size)


def rounded_mask(size: tuple[int, int], radius: int, ss: int = 4) -> Image.Image:
    w, h = size
    big = Image.new("L", (w * ss, h * ss), 0)
    ImageDraw.Draw(big).rounded_rectangle(
        (0, 0, w * ss - 1, h * ss - 1), radius=radius * ss, fill=255
    )
    return big.resize((w, h), Image.LANCZOS)


def make_bg(w: int, h: int) -> Image.Image:
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    t = (xx / (w - 1) + yy / (h - 1)) / 2.0
    a = np.array((0x6E, 0x5B, 0xFF), np.float32)
    b = np.array((0x1C, 0x11, 0x45), np.float32)
    arr = a[None, None, :] * (1 - t[..., None]) + b[None, None, :] * t[..., None]
    glows = [
        (w * 0.28, h * 0.16, max(w, h) * 0.60, (255, 255, 255), 0.16, 2.2),
        (w * 0.80, h * 0.86, max(w, h) * 0.55, (0x39, 0xE0, 0xFF), 0.10, 2.0),
    ]
    for cx, cy, radius, color, strength, power in glows:
        d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2) / radius
        wgt = np.clip(1 - d, 0, 1) ** power * strength
        arr = arr * (1 - wgt[..., None]) + np.array(color, np.float32) * wgt[..., None]
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8)).convert("RGBA")


def draw_centered(
    draw: ImageDraw.ImageDraw,
    cx: float,
    y: float,
    text: str,
    fnt: ImageFont.FreeTypeFont,
    fill: tuple[int, int, int],
) -> int:
    box = draw.textbbox((0, 0), text, font=fnt)
    w = box[2] - box[0]
    h = box[3] - box[1]
    draw.text((cx - w / 2 - box[0], y - box[1]), text, font=fnt, fill=fill)
    return int(h)


def draw_left(
    draw: ImageDraw.ImageDraw,
    x: float,
    y: float,
    text: str,
    fnt: ImageFont.FreeTypeFont,
    fill: tuple[int, int, int],
) -> int:
    box = draw.textbbox((0, 0), text, font=fnt)
    draw.text((x - box[0], y - box[1]), text, font=fnt, fill=fill)
    return int(box[3] - box[1])


def paste_phone(
    canvas: Image.Image,
    screenshot: Image.Image,
    center_x: int,
    top_y: int,
    phone_height: int,
) -> None:
    """Draw screenshot inside a rounded phone frame, centered at center_x."""
    sw, sh = screenshot.size
    inner_h = phone_height - 2 * 14
    inner_w = int(round(inner_h * sw / sh))
    outer_w = inner_w + 2 * 14
    outer_h = phone_height
    left = center_x - outer_w // 2

    # Soft shadow
    shadow = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle(
        (left + 10, top_y + 26, left + outer_w + 10, top_y + outer_h + 26),
        radius=72,
        fill=(8, 4, 28, 150),
    )
    shadow = shadow.filter(ImageFilter.GaussianBlur(34))
    canvas.alpha_composite(shadow)

    # Phone bezel
    draw = ImageDraw.Draw(canvas)
    draw.rounded_rectangle(
        (left, top_y, left + outer_w, top_y + outer_h),
        radius=64,
        fill=(14, 10, 34, 255),
    )

    # Screenshot with rounded corners
    inner = screenshot.resize((inner_w, inner_h), Image.LANCZOS).convert("RGBA")
    mask = rounded_mask((inner_w, inner_h), 50)
    inner.putalpha(mask)
    canvas.alpha_composite(inner, (left + 14, top_y + 14))

    # Bezel highlight
    draw.rounded_rectangle(
        (left + 1, top_y + 1, left + outer_w - 1, top_y + outer_h - 1),
        radius=64,
        outline=(255, 255, 255, 36),
        width=2,
    )


def brand_mark(canvas: Image.Image, cx: int | None, x: int, y: int, icon_size: int) -> None:
    icon = Image.open(ICON_PATH).convert("RGBA").resize((icon_size, icon_size), Image.LANCZOS)
    if cx is not None:
        icon_x = cx - icon_size // 2
    else:
        icon_x = x
    canvas.alpha_composite(icon, (icon_x, y))


# ---------------------------------------------------------------- portrait


def portrait_feature(scene: dict) -> Image.Image:
    w, h = 1080, 1920
    canvas = make_bg(w, h)
    draw = ImageDraw.Draw(canvas)

    # Brand mark row (centered)
    icon_size = 56
    label_font = font(28, bold=True)
    label = "DrumKit Valley"
    box = draw.textbbox((0, 0), label, font=label_font)
    total_w = icon_size + 12 + (box[2] - box[0])
    start_x = (w - total_w) // 2
    brand_mark(canvas, None, start_x, 92, icon_size)
    draw_left(draw, start_x + icon_size + 12, 104, label, label_font, SOFT)

    # Title (two lines)
    f_title = font(88, bold=True)
    y = 196
    for line in scene["title"]:
        y += draw_centered(draw, w / 2, y, line, f_title, WHITE) + 14

    # Subtitle
    f_sub = font(36)
    y += 8
    lines = [scene["sub"]]
    for line in lines:
        y += draw_centered(draw, w / 2, y, line, f_sub, SOFT) + 6

    # Phone mockup
    shot = Image.open(RAW_DIR / scene["img"]).convert("RGBA")
    paste_phone(canvas, shot, w // 2, 610, 1210)
    return canvas


def portrait_intro() -> Image.Image:
    w, h = 1080, 1920
    canvas = make_bg(w, h)
    draw = ImageDraw.Draw(canvas)
    brand_mark(canvas, w // 2, 0, 380, 400)
    y = 850
    y += draw_centered(draw, w / 2, y, "DrumKit Valley", font(110, bold=True), WHITE) + 24
    y += draw_centered(draw, w / 2, y, "无线电子架子鼓控制 App", font(46), SOFT) + 40
    draw_centered(draw, w / 2, y, "设备管理 · 音色切换 · 音量控制", font(34), ACCENT)
    return canvas


def portrait_outro() -> Image.Image:
    w, h = 1080, 1920
    canvas = make_bg(w, h)
    draw = ImageDraw.Draw(canvas)
    brand_mark(canvas, w // 2, 0, 520, 320)
    y = 930
    y += draw_centered(draw, w / 2, y, "开始掌控你的节奏", font(86, bold=True), WHITE) + 26
    draw_centered(draw, w / 2, y, "DrumKit Valley", font(46), ACCENT)
    return canvas


# ---------------------------------------------------------------- landscape


def landscape_feature(scene: dict) -> Image.Image:
    w, h = 1920, 1080
    canvas = make_bg(w, h)
    draw = ImageDraw.Draw(canvas)

    x = 116
    brand_mark(canvas, None, x, 118, 64)
    draw_left(draw, x + 80, 134, "DrumKit Valley", font(32, bold=True), SOFT)

    f_title = font(104, bold=True)
    y = 250
    for line in scene["title"]:
        y += draw_left(draw, x, y, line, f_title, WHITE) + 18

    y += 22
    draw_left(draw, x, y, scene["sub"], font(36), SOFT)

    shot = Image.open(RAW_DIR / scene["img"]).convert("RGBA")
    paste_phone(canvas, shot, 1510, 60, 960)
    return canvas


def landscape_intro() -> Image.Image:
    w, h = 1920, 1080
    canvas = make_bg(w, h)
    draw = ImageDraw.Draw(canvas)
    brand_mark(canvas, None, 250, 330, 420)
    x = 720
    y = 390
    y += draw_left(draw, x, y, "DrumKit Valley", font(118, bold=True), WHITE) + 26
    y += draw_left(draw, x, y, "无线电子架子鼓控制 App", font(48), SOFT) + 34
    draw_left(draw, x, y, "设备管理 · 音色切换 · 音量控制", font(36), ACCENT)
    return canvas


def landscape_outro() -> Image.Image:
    w, h = 1920, 1080
    canvas = make_bg(w, h)
    draw = ImageDraw.Draw(canvas)
    brand_mark(canvas, None, 330, 380, 320)
    x = 760
    y = 420
    y += draw_left(draw, x, y, "开始掌控你的节奏", font(96, bold=True), WHITE) + 26
    draw_left(draw, x, y, "DrumKit Valley", font(48), ACCENT)
    return canvas


# ---------------------------------------------------------------- audio


def synthesize_beat(duration: float, sr: int = 48000) -> np.ndarray:
    rng = np.random.default_rng(7)
    n = int(duration * sr)
    buf = np.zeros((n, 2), dtype=np.float32)

    def add(sig: np.ndarray, t0: float, gain: float = 1.0, pan: float = 0.0) -> None:
        i0 = int(t0 * sr)
        if i0 >= n:
            return
        m = min(len(sig), n - i0)
        left = gain * (1.0 - max(0.0, pan))
        right = gain * (1.0 + min(0.0, pan))
        buf[i0:i0 + m, 0] += sig[:m] * left
        buf[i0:i0 + m, 1] += sig[:m] * right

    def kick() -> np.ndarray:
        t = np.arange(int(0.28 * sr)) / sr
        f = 46 + 120 * np.exp(-t * 26)
        phase = 2 * np.pi * np.cumsum(f) / sr
        env = np.exp(-t * 15)
        click = np.exp(-t * 220) * 0.25
        return (np.sin(phase) * env + click).astype(np.float32)

    def snare() -> np.ndarray:
        m = int(0.2 * sr)
        t = np.arange(m) / sr
        noise = rng.normal(0, 1, m).astype(np.float32)
        noise = np.diff(noise, prepend=0.0)  # high-pass-ish
        tone = np.sin(2 * np.pi * 185 * t).astype(np.float32)
        env = np.exp(-t * 24)
        tone_env = np.exp(-t * 34)
        return (0.62 * noise * env + 0.45 * tone * tone_env).astype(np.float32)

    def hat(open_: bool = False) -> np.ndarray:
        dur = 0.22 if open_ else 0.055
        m = int(dur * sr)
        t = np.arange(m) / sr
        noise = rng.normal(0, 1, m).astype(np.float32)
        noise = np.diff(np.diff(noise, prepend=0.0), prepend=0.0)
        env = np.exp(-t * (16 if open_ else 85))
        return (noise * env).astype(np.float32)

    def crash() -> np.ndarray:
        m = int(1.2 * sr)
        t = np.arange(m) / sr
        noise = rng.normal(0, 1, m).astype(np.float32)
        noise = np.diff(noise, prepend=0.0)
        env = np.exp(-t * 3.2)
        return (noise * env).astype(np.float32)

    k, s, h, ho, c = kick(), snare(), hat(), hat(True), crash()
    bpm = 120.0
    beat = 60.0 / bpm
    bar = 4 * beat
    bars = int(math.ceil(duration / bar)) + 1
    for b in range(bars):
        t0 = b * bar
        # kick on 1 and 3, extra on the "and" of 3
        for off in (0.0, 2 * beat, 2.5 * beat):
            add(k, t0 + off, 0.95)
        # snare on 2 and 4
        for off in (1 * beat, 3 * beat):
            add(s, t0 + off, 0.85)
        # hi-hat 8th notes
        for i in range(8):
            add(h, t0 + i * beat / 2, 0.32 if i % 2 else 0.42, pan=0.15)
        # open hat accent on the "and" of 4, every second bar
        if b % 2 == 1:
            add(ho, t0 + 3.5 * beat, 0.32, pan=0.15)
    add(c, 0.0, 0.55, pan=0.1)
    add(c, 4 * bar, 0.42, pan=-0.1)
    add(c, 8 * bar, 0.42, pan=0.1)

    # Normalize
    peak = float(np.max(np.abs(buf)))
    if peak > 0:
        buf *= 0.86 / peak
    # Small fades to avoid clicks
    fade = int(0.05 * sr)
    buf[:fade] *= np.linspace(0, 1, fade)[:, None]
    buf[-fade:] *= np.linspace(1, 0, fade)[:, None]
    return buf


def write_wav(path: Path, stereo: np.ndarray, sr: int = 48000) -> None:
    data = np.clip(stereo * 32767.0, -32768, 32767).astype(np.int16)
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(data.tobytes())


# ---------------------------------------------------------------- video


def run_ffmpeg(scenes: list[Path], audio: Path, out: Path, duration: float) -> None:
    n = len(scenes)
    overlap = 0.5
    scene_len = 3.2
    total = n * scene_len - (n - 1) * overlap
    args = ["ffmpeg", "-y", "-hide_banner", "-loglevel", "error"]
    for p in scenes:
        args += ["-loop", "1", "-t", f"{scene_len:.2f}", "-i", str(p)]
    args += ["-i", str(audio)]

    filters = []
    for i in range(n):
        filters.append(f"[{i}:v]fps=30,format=yuv420p,settb=AVTB[v{i}]")
    prev = "v0"
    for i in range(1, n):
        offset = i * (scene_len - overlap)
        filters.append(
            f"[{prev}][v{i}]xfade=transition=fade:duration={overlap}:offset={offset:.2f}[x{i}]"
        )
        prev = f"x{i}"
    filters.append(
        f"[{prev}]fade=t=in:st=0:d=0.35,fade=t=out:st={total - 0.5:.2f}:d=0.5[vout]"
    )
    args += [
        "-filter_complex",
        ";".join(filters),
        "-map",
        "[vout]",
        "-map",
        f"{n}:a",
        "-c:v",
        "libx264",
        "-preset",
        "medium",
        "-crf",
        "19",
        "-pix_fmt",
        "yuv420p",
        "-c:a",
        "aac",
        "-b:a",
        "160k",
        "-t",
        f"{total:.2f}",
        "-movflags",
        "+faststart",
        str(out),
    ]
    subprocess.run(args, check=True)
    print(f"video: {out.relative_to(ROOT)} ({out.stat().st_size / 1024 / 1024:.1f} MB, {total:.1f}s)")


def main() -> None:
    STORE_DIR.mkdir(parents=True, exist_ok=True)
    SCENE_DIR.mkdir(parents=True, exist_ok=True)

    # 1) Store screenshots (450x800) for the six feature scenes.
    feature_scenes = [s for s in SCENES if "img" in s]
    store_names = {
        "02_home_connected.png": "01_home.png",
        "03_device_list.png": "02_devices.png",
        "04_device_edit.png": "03_device_edit.png",
        "05_sound_select.png": "04_sound.png",
        "06_settings.png": "05_settings.png",
        "01_home_connect.png": "06_connect.png",
    }
    for old_file in STORE_DIR.glob("*.png"):
        old_file.unlink()
    for idx, scene in enumerate(feature_scenes, start=1):
        img = portrait_feature(scene)
        img = img.resize((450, 800), Image.LANCZOS)
        out = STORE_DIR / store_names[scene["img"]]
        img.convert("RGB").save(out, optimize=True)
        print(f"screenshot: {out.relative_to(ROOT)} ({img.size[0]}x{img.size[1]})")

    # 2) Portrait video scenes
    portrait_scenes: list[Path] = []
    for i, scene in enumerate(SCENES):
        if scene.get("kind") == "intro":
            img = portrait_intro()
            name = "00_intro.png"
        elif scene.get("kind") == "outro":
            img = portrait_outro()
            name = "99_outro.png"
        else:
            img = portrait_feature(scene)
            name = f"p{i:02d}_{scene['img']}"
        p = SCENE_DIR / name
        img.convert("RGB").save(p, optimize=True)
        portrait_scenes.append(p)

    # 3) Landscape video scenes
    landscape_scenes: list[Path] = []
    for i, scene in enumerate(SCENES):
        if scene.get("kind") == "intro":
            img = landscape_intro()
            name = "land_00_intro.png"
        elif scene.get("kind") == "outro":
            img = landscape_outro()
            name = "land_99_outro.png"
        else:
            img = landscape_feature(scene)
            name = f"land_p{i:02d}.png"
        p = SCENE_DIR / name
        img.convert("RGB").save(p, optimize=True)
        landscape_scenes.append(p)

    # 4) Video length and audio
    n = len(SCENES)
    duration = n * 3.2 - (n - 1) * 0.5
    audio = VIDEO_DIR / "preview_audio.wav"
    write_wav(audio, synthesize_beat(duration + 0.4))
    print(f"audio: {audio.relative_to(ROOT)} ({duration + 0.4:.1f}s, original synthesized drum groove)")

    # 5) Encode videos
    run_ffmpeg(
        portrait_scenes,
        audio,
        VIDEO_DIR / "drumkit_valley_preview_portrait.mp4",
        duration,
    )
    run_ffmpeg(
        landscape_scenes,
        audio,
        VIDEO_DIR / "drumkit_valley_preview_landscape.mp4",
        duration,
    )

    # 6) Poster image from intro scene
    Image.open(SCENE_DIR / "00_intro.png").save(VIDEO_DIR / "poster_portrait.png")
    Image.open(SCENE_DIR / "land_00_intro.png").save(VIDEO_DIR / "poster_landscape.png")
    print("done")


if __name__ == "__main__":
    main()
