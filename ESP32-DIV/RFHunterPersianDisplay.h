#pragma once

// Passive RF Hunter only. Does not change the global language or other menus.
#include <TFT_eSPI.h>
#include <cstring>
#include "RFHunterPersianAssets.h"

inline bool rfHunterDrawPersianCentered(TFT_eSPI& screen, const char* key,
                                       int cx, int cy, uint16_t foreground,
                                       uint16_t background, int maxWidth,
                                       int maxHeight) {
  if (!key || !*key || maxWidth <= 0 || maxHeight <= 0) return false;
  uint32_t hash = 2166136261u;
  for (const char* c = key; *c; ++c) {
    hash ^= (uint8_t)*c;
    hash *= 16777619u;
  }

  size_t low = 0, high = kRFHunterFaAssetCount;
  while (low < high) {
    const size_t mid = low + (high - low) / 2;
    if (pgm_read_dword(&kRFHunterFaAssets[mid].hash) < hash) low = mid + 1;
    else high = mid;
  }
  if (low >= kRFHunterFaAssetCount ||
      pgm_read_dword(&kRFHunterFaAssets[low].hash) != hash) return false;

  RFHunterFaAsset asset{};
  memcpy_P(&asset, &kRFHunterFaAssets[low], sizeof(asset));
  if (!asset.key || std::strcmp(key, asset.key) != 0 ||
      !asset.width || !asset.height || asset.width > maxWidth ||
      asset.height > maxHeight || asset.stride != (asset.width + 7u) / 8u ||
      asset.offset > sizeof(kRFHunterFaBitmap) ||
      (uint32_t)asset.stride * asset.height > sizeof(kRFHunterFaBitmap) - asset.offset) {
    return false;
  }

  const int left = cx - asset.width / 2;
  const int top = cy - asset.height / 2;
  if (left < 0 || top < 0 || left + asset.width > screen.width() ||
      top + asset.height > screen.height()) return false;
  screen.startWrite();
  screen.fillRect(left, top, asset.width, asset.height, background);
  for (uint16_t row = 0; row < asset.height; ++row) {
    uint16_t col = 0;
    while (col < asset.width) {
      const auto lit = [&](uint16_t x) {
        const uint32_t offset = asset.offset + (uint32_t)row * asset.stride + x / 8u;
        return (pgm_read_byte(&kRFHunterFaBitmap[offset]) & (0x80u >> (x % 8u))) != 0;
      };
      if (!lit(col)) {
        ++col;
        continue;
      }
      const uint16_t start = col++;
      while (col < asset.width && lit(col)) ++col;
      screen.drawFastHLine(left + start, top + row, col - start, foreground);
    }
  }
  screen.endWrite();
  return true;
}
