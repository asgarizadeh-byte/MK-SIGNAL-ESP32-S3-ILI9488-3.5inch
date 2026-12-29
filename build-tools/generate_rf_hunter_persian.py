#!/usr/bin/env python3
"""Generate 1-bit RTL text assets for the passive RF Hunter screen only.
Requires Pillow built with libraqm and fonttools. Run with --font <licensed Persian-capable TTF>.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, features
from fontTools.ttLib import TTFont
import unicodedata

# English lookup key, Persian wording, maximum pixel width, height, nominal size.
LABELS = [
    ("RF Hunter", "آشکارساز سیگنال", 288, 33, 25),
    ("Measurement stopped", "اندازه‌گیری متوقف شد", 288, 27, 21),
    ("Restore carrier power first", "ابتدا تغذیه برد جانبی را وصل کنید", 288, 26, 20),
    ("Reboot returns to normal firmware", "راه‌اندازی مجدد برای بازگشت به حالت عادی", 288, 26, 20),
    ("POWER RESTORED / RESTART", "تغذیه وصل شد؛ راه‌اندازی مجدد", 270, 30, 21),
    ("Measurement blocked", "اندازه‌گیری مسدود شد", 288, 27, 21),
    ("Check the hardware before retrying", "سخت‌افزار را بررسی کنید", 288, 26, 20),
    ("Measuring baseline...", "در حال تنظیم خط مبنا", 288, 32, 24),
    ("Keep the sensor still", "آشکارساز را ثابت نگه دارید", 288, 26, 20),
    ("Wi-Fi / Bluetooth OFF", "وای‌فای و بلوتوث خاموش", 288, 26, 20),
    ("ADC invalid or at limit", "ورودی نامعتبر یا اشباع است", 288, 26, 20),
    ("Check VOUT and common ground", "خروجی و زمین مشترک را بررسی کنید", 288, 26, 20),
    ("Switch off external modules", "تغذیه تجهیزات خارجی را قطع کنید", 288, 26, 20),
    ("Keep detector and display powered", "تغذیه آشکارساز و نمایشگر برقرار بماند", 288, 26, 20),
    ("Switch to center: both rails off", "کلید را در حالت وسط بگذارید", 288, 26, 20),
    ("Switch off PN532 separately", "برق این ماژول را جداگانه قطع کنید", 288, 26, 20),
    ("Power-off is not auto-verified", "قطع تغذیه خودکار تأیید نمی‌شود", 288, 26, 20),
    ("Then tap to set the baseline", "سپس برای تنظیم خط مبنا لمس کنید", 288, 26, 20),
    ("POWER CHECKED / START", "تغذیه بررسی شد؛ شروع", 270, 30, 21),
    ("EXIT", "خروج", 270, 28, 22),
    ("RF SOUND ON", "صدا روشن", 124, 26, 21),
    ("RF SOUND OFF", "صدا خاموش", 124, 26, 21),
    ("MASTER MUTED", "صدای کل قطع", 124, 26, 19),
    ("Wi-Fi / BLE OFF", "وای‌فای و بلوتوث خاموش", 288, 22, 18),
    ("Rise above baseline", "افزایش نسبت به خط مبنا", 288, 22, 18),
    ("Lower threshold = more sensitive", "آستانه کمتر، حساسیت بیشتر", 288, 23, 18),
    ("SET BASELINE", "تنظیم خط مبنا", 124, 26, 21),
    ("STEP 1 mV", "گام ۱ میلی‌ولت", 124, 22, 21),
    ("STEP 10 mV", "گام ۱۰ میلی‌ولت", 124, 22, 21),
    ("Radio or GPIO shutdown failed", "خاموشی رادیو یا پایه تأیید نشد", 288, 26, 20),
    ("ADC setup / calibration failed", "خطای راه‌اندازی یا کالیبراسیون ورودی", 288, 26, 20),
    ("Radio or GPIO state changed", "وضعیت رادیو یا پایه تغییر کرد", 288, 26, 20),
]

def fnv1a(text):
    h = 2166136261
    for b in text.encode("utf-8"):
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h

def shaped_bitmap(text, font_path, max_w, max_h, nominal):
    for size in range(nominal, 11, -1):
        font = ImageFont.truetype(str(font_path), size=size, layout_engine=ImageFont.Layout.RAQM)
        bbox = font.getbbox(text, direction="rtl", language="fa")
        if not bbox:
            raise ValueError(f"No glyphs: {text}")
        l, t, r, b = bbox
        image = Image.new("L", (max(1, r-l+4), max(1, b-t+4)), 0)
        ImageDraw.Draw(image).text((2-l, 2-t), text, font=font, fill=255, direction="rtl", language="fa")
        image = image.point(lambda x: 255 if x >= 100 else 0)
        ink = image.getbbox()
        if not ink:
            continue
        image = image.crop(ink).convert("1")
        if image.width <= max_w and image.height <= max_h:
            return image, size
    raise ValueError(f"Text will not fit {max_w}x{max_h}: {text}")

def pack(bitmap):
    w, h = bitmap.size
    stride = (w+7)//8
    raw = bytearray(stride*h)
    for y in range(h):
        for x in range(w):
            if bitmap.getpixel((x, y)):
                raw[y*stride+(x//8)] |= 0x80 >> (x % 8)
    return bytes(raw)

def generate(font_path, out, preview=None):
    if not features.check_feature("raqm"):
        raise RuntimeError("Pillow with libraqm is required for Persian joining and bidi shaping")
    with TTFont(font_path) as font:
        cmap = font.getBestCmap()
    missing = {ch for _, text, *_ in LABELS for ch in text
               if not ch.isspace() and unicodedata.category(ch) != "Cf" and ord(ch) not in cmap}
    if missing:
        raise ValueError(f"Font is missing glyphs: {sorted(missing)}")
    hashes = [fnv1a(x[0]) for x in LABELS]
    if len(set(hashes)) != len(hashes):
        raise ValueError("Duplicate or colliding lookup keys")
    data = bytearray()
    entries, images = [], []
    for key, text, w, h, size in LABELS:
        bitmap, used = shaped_bitmap(text, font_path, w, h, size)
        stride = (bitmap.width+7)//8
        offset = len(data)
        packed = pack(bitmap)
        # Verify exact bit packing, including row padding.
        if used < 16:
            raise ValueError(f"Label below 16 px: {key}")
        unused = stride * 8 - bitmap.width
        if any(byte & ((1 << unused) - 1) for byte in packed[stride-1::stride]):
            raise ValueError(f"Nonzero row padding: {key}")
        assert len(packed) == stride*bitmap.height
        assert all(bool(bitmap.getpixel((x, y))) == bool(packed[y*stride+x//8] & (0x80 >> (x%8)))
                   for y in range(bitmap.height) for x in range(bitmap.width))
        data.extend(packed)
        entries.append((fnv1a(key), key, bitmap.width, bitmap.height, stride, offset))
        images.append((key, bitmap, used))
    lines = [
        "// Generated by build-tools/generate_rf_hunter_persian.py; do not edit.",
        "// Persian labels: passive RF Hunter screen only; font rendered under SIL OFL 1.1.",
        "#pragma once", "#include <Arduino.h>", "",
        "struct RFHunterFaAsset { uint32_t hash; const char* key; uint16_t width, height, stride; uint32_t offset; };",
        "static const RFHunterFaAsset kRFHunterFaAssets[] PROGMEM = {",
    ]
    import json
    for digest, key, w, h, stride, offset in sorted(entries):
        lines.append(f"  {{0x{digest:08x}u, {json.dumps(key)}, {w}, {h}, {stride}, {offset}u}},")
    lines += ["};", "static const uint8_t kRFHunterFaBitmap[] PROGMEM = {"]
    for i in range(0, len(data), 24):
        lines.append("  " + ",".join(f"0x{v:02x}" for v in data[i:i+24]) + ",")
    lines += ["};", "static constexpr size_t kRFHunterFaAssetCount = sizeof(kRFHunterFaAssets) / sizeof(kRFHunterFaAssets[0]);", ""]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines), encoding="utf-8")
    if preview:
        sheet = Image.new("RGB", (650, len(images)*36+8), "#20252a")
        d = ImageDraw.Draw(sheet)
        for i, (key, bitmap, used) in enumerate(images):
            y = i*36+4
            d.text((5, y+10), f"{key} [{used}px]", fill="#eee")
            sheet.paste("#60fc56", (344+(290-bitmap.width)//2, y+(32-bitmap.height)//2), bitmap)
        sheet.save(preview)
    print(f"{len(entries)} unique shaped labels, {len(data)} bitmap bytes, all bounds and packed pixels validated")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", type=Path, default=Path("/usr/share/fonts/truetype/noto/NotoSansArabic-Regular.ttf"))
    parser.add_argument("--output", type=Path, default=Path("ESP32-DIV/RFHunterPersianAssets.h"))
    parser.add_argument("--preview", type=Path)
    args = parser.parse_args()
    generate(args.font, args.output, args.preview)
