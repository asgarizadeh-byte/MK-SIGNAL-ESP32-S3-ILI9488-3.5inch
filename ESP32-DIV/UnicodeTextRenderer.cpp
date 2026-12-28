#include "UnicodeTextRenderer.h"

#include "UnicodeTextAssets.h"
#include "PersianUiAssets.h"
#include <cstring>

namespace {

uint32_t textHash(const char* text) {
  uint32_t hash = 2166136261u;
  if (!text) return hash;
  while (*text) {
    hash ^= (uint8_t)*text++;
    hash *= 16777619u;
  }
  return hash;
}

bool findAsset(const char* text, UnicodeTextAsset& out) {
  if (!text || !*text) return false;
  const uint32_t wanted = textHash(text);
  size_t low = 0;
  size_t high = kUnicodeTextAssetCount;
  while (low < high) {
    const size_t mid = low + ((high - low) / 2u);
    const uint32_t value =
        pgm_read_dword(&kUnicodeTextAssets[mid].hash);
    if (value < wanted) low = mid + 1u;
    else high = mid;
  }
  if (low >= kUnicodeTextAssetCount ||
      pgm_read_dword(&kUnicodeTextAssets[low].hash) != wanted) {
    return false;
  }
  memcpy_P(&out, &kUnicodeTextAssets[low], sizeof(out));
  return true;
}

bool findPersianAsset(const char* text, PersianUiAsset& out) {
  if (!text || !*text) return false;
  const uint32_t wanted = textHash(text);
  size_t low = 0, high = kPersianUiAssetCount;
  while (low < high) {
    const size_t mid = low + (high - low) / 2u;
    if (pgm_read_dword(&kPersianUiAssets[mid].hash) < wanted) low = mid + 1u;
    else high = mid;
  }
  if (low >= kPersianUiAssetCount ||
      pgm_read_dword(&kPersianUiAssets[low].hash) != wanted) return false;
  memcpy_P(&out, &kPersianUiAssets[low], sizeof(out));
  return out.text && std::strcmp(out.text, text) == 0 && out.width && out.height &&
         out.stride == (out.width + 7u) / 8u && out.offset <= sizeof(kPersianUiBitmap) &&
         (uint32_t)out.stride * out.height <= sizeof(kPersianUiBitmap) - out.offset;
}

}  // namespace

bool unicodeTextMetrics(const char* utf8, UnicodeTextMetrics& out) {
  PersianUiAsset persian{};
  if (findPersianAsset(utf8, persian)) {
    out.width = persian.width;
    out.height = persian.height;
    return true;
  }
  UnicodeTextAsset asset{};
  if (!findAsset(utf8, asset)) return false;
  out.width = asset.width;
  out.height = asset.height;
  return true;
}

namespace {
template <typename TextAsset>
int16_t drawPackedText(TFT_eSPI& display, const TextAsset& asset, const uint8_t* bitmap,
                       int32_t x, int32_t y, uint16_t foreground, uint16_t background) {
  if (foreground != background) {
    display.fillRect(x, y, asset.width, asset.height, background);
  }
  for (uint16_t row = 0; row < asset.height; ++row) {
    uint16_t column = 0;
    while (column < asset.width) {
      const uint32_t byteOffset =
          asset.offset + (uint32_t)row * asset.stride + (column >> 3);
      const uint8_t packed = pgm_read_byte(bitmap + byteOffset);
      const bool lit = (packed & (0x80u >> (column & 7u))) != 0u;
      if (!lit) {
        ++column;
        continue;
      }
      const uint16_t start = column;
      do {
        ++column;
        if (column >= asset.width) break;
        const uint32_t nextOffset =
            asset.offset + (uint32_t)row * asset.stride + (column >> 3);
        const uint8_t next = pgm_read_byte(bitmap + nextOffset);
        if ((next & (0x80u >> (column & 7u))) == 0u) break;
      } while (true);
      display.drawFastHLine(x + start, y + row, column - start, foreground);
    }
  }
  return (int16_t)asset.width;
}

}  // namespace

int16_t unicodeTextDraw(TFT_eSPI& display, const char* utf8, int32_t x,
                        int32_t y, uint16_t foreground, uint16_t background) {
  PersianUiAsset persian{};
  if (findPersianAsset(utf8, persian)) {
    return drawPackedText(display, persian, kPersianUiBitmap, x, y, foreground, background);
  }
  UnicodeTextAsset asset{};
  if (!findAsset(utf8, asset)) return 0;
  return drawPackedText(display, asset, kUnicodeTextBitmap, x, y, foreground, background);
}
