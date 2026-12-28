#!/usr/bin/env python3
"""Generate neutral Persian settings/navigation labels; other keys stay English."""
import argparse
from pathlib import Path
import json
from PIL import features
from fontTools.ttLib import TTFont
import unicodedata
from generate_rf_hunter_persian import shaped_bitmap, pack, fnv1a

TRANSLATIONS = [
    ("Settings", "تنظیمات"), ("Tools", "ابزارها"), ("About", "درباره"),
    ("Back", "بازگشت"), ("Save", "ذخیره"), ("Exit", "خروج"),
    ("Brightness", "روشنایی"), ("Theme", "پوسته"), ("Language", "زبان"),
    ("English", "انگلیسی"), ("Persian", "فارسی"), ("Dark", "تیره"),
    ("Light", "روشن"), ("OK", "تأیید"), ("Sound", "صدا"),
    ("@nav.back", "برگشت"), ("@nav.exit", "خروج"), ("@nav.prev", "قبلی"),
    ("@nav.next", "بعدی"), ("@nav.view", "نمایش"), ("@nav.open", "باز"),
    ("@nav.refresh", "تازه"), ("@nav.scan", "Scan"), ("@nav.rescan", "Rescan"),
]

def generate(font, output_dir):
    if not features.check_feature("raqm"):
        raise RuntimeError("Pillow with libraqm is required")
    with TTFont(font) as tt:
        cmap = tt.getBestCmap()
    strings = {v for _, v in TRANSLATIONS if not v.isascii()}
    missing = {c for s in strings for c in s if not c.isspace() and
               unicodedata.category(c) != "Cf" and ord(c) not in cmap}
    if missing:
        raise ValueError(f"Missing font glyphs: {sorted(missing)}")
    if len({fnv1a(s) for s in strings}) != len(strings):
        raise ValueError("Persian UI hash collision")
    if len({k for k, _ in TRANSLATIONS}) != len(TRANSLATIONS):
        raise ValueError("Duplicate translation keys")
    output_dir.mkdir(parents=True, exist_ok=True)
    esc = lambda s: json.dumps(s, ensure_ascii=False)
    mapping = ["// Generated neutral Persian labels; untranslated entries use English.",
               "#pragma once",
               "struct PersianUiTranslation { const char* en; const char* fa; };",
               "static const PersianUiTranslation kPersianUiTranslations[] = {"]
    mapping += [f"  {{{esc(k)}, {esc(v)}}}," for k, v in TRANSLATIONS]
    mapping += ["};", ""]
    (output_dir / "PersianUiTranslations.h").write_text("\n".join(mapping), encoding="utf-8")
    data = bytearray()
    entries = []
    for value in sorted(strings):
        compact = any(k.startswith("@nav.") and v == value for k, v in TRANSLATIONS)
        bitmap, _ = shaped_bitmap(value, font, 54 if compact else 180, 18 if compact else 22, 18 if compact else 20)
        stride = (bitmap.width + 7) // 8
        packed = pack(bitmap)
        assert len(packed) == stride * bitmap.height
        assert all(bool(bitmap.getpixel((x, y))) == bool(packed[y * stride + x // 8] & (0x80 >> (x % 8)))
                   for y in range(bitmap.height) for x in range(bitmap.width))
        entries.append((fnv1a(value), value, bitmap.width, bitmap.height, stride, len(data)))
        data.extend(packed)
    hdr = ["// Generated Persian UI assets; Noto Sans Arabic, SIL OFL 1.1.",
           "#pragma once", "#include <Arduino.h>",
           "struct PersianUiAsset { uint32_t hash; const char* text; uint16_t width, height, stride; uint32_t offset; };",
           "static const PersianUiAsset kPersianUiAssets[] PROGMEM = {"]
    for h, s, w, ht, stride, offset in sorted(entries):
        hdr.append(f"  {{0x{h:08x}u, {esc(s)}, {w}, {ht}, {stride}, {offset}u}},")
    hdr += ["};", "static const uint8_t kPersianUiBitmap[] PROGMEM = {"]
    for i in range(0, len(data), 24):
        hdr.append("  " + ",".join(f"0x{b:02x}" for b in data[i:i+24]) + ",")
    hdr += ["};", "static constexpr size_t kPersianUiAssetCount = sizeof(kPersianUiAssets) / sizeof(kPersianUiAssets[0]);", ""]
    (output_dir / "PersianUiAssets.h").write_text("\n".join(hdr), encoding="utf-8")
    print(f"{len(TRANSLATIONS)} neutral labels; {len(entries)} shaped Persian bitmaps; {len(data)} bitmap bytes verified")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--font", type=Path, default=Path("/usr/share/fonts/truetype/noto/NotoSansArabic-Regular.ttf"))
    p.add_argument("--output-dir", type=Path, default=Path("ESP32-DIV"))
    a = p.parse_args()
    generate(a.font, a.output_dir)
