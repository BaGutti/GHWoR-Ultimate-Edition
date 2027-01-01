// ghwor - a song's converted pak looked at before the game reads it (chart_check.h; docs/technical/broken-songs.md).
//
// The pak: entries of 32 bytes (kind, offset from the entry's head, size, -, name, file's name, -, flags; 160 more with
// flag 0x20) up to the "last" one. A .qb inside: a head of 28 bytes, then items "00 20 TT 00", key, file's key, value
// or offset, 0. A struct: 00000100 and its first component; a component: "00 01 TT 00", key, value or offset, the next
// one's offset or 0. Offsets are from the .qb's start.

#include "chart_check.h"

#include <cstdio>
#include <stdexcept>

namespace ghwor {
namespace {

constexpr uint32_t kQbKind = 0xA7F505C4;                       // .qb
constexpr uint32_t kLast = 0x2CB3EF3B, kLastOld = 0xB524565F;  // .last, last
constexpr uint32_t kUnset = 0x69696969;                        // a reference without a struct
constexpr int kDeepest = 64;
constexpr uint8_t kText = 0x03, kWideText = 0x04, kStruct = 0x0A, kArray = 0x0C;

struct Fault : std::runtime_error {
  using std::runtime_error::runtime_error;
};

class Qb {
 public:
  explicit Qb(std::span<const uint8_t> data) : data_(data) {}

  void Check() const {
    if (data_.size() < 40) return;
    const uint32_t file = Word(36);
    for (size_t at = 28; at + 20 <= data_.size(); at += 4) {
      if (data_[at] != 0 || data_[at + 1] != 0x20 || data_[at + 3] != 0 || Word(at + 8) != file || Word(at + 16) != 0) {
        continue;
      }
      item_ = Word(at + 4);
      Value(data_[at + 2], Word(at + 12), 0);
      at += 16;
    }
  }

 private:
  uint32_t Word(size_t at) const {
    if (at > data_.size() || data_.size() - at < 4) Fail("a value past the file's end", at);
    return uint32_t(data_[at]) << 24 | uint32_t(data_[at + 1]) << 16 | uint32_t(data_[at + 2]) << 8 | data_[at + 3];
  }
  [[noreturn]] void Fail(const char* what, size_t at) const {
    char text[128];
    std::snprintf(text, sizeof text, "%s (item %08X, at %zX)", what, item_, at);
    throw Fault(text);
  }
  // The bytes a text takes, its zero and the fill up to a multiple of 4 among them.
  size_t TextRoom(uint8_t type, size_t at) const {
    const size_t letter = type == kWideText ? 2 : 1;
    for (size_t i = at; i <= data_.size() && data_.size() - i >= letter; i += letter) {
      if (data_[i] == 0 && (letter == 1 || data_[i + 1] == 0)) return (i - at + letter + 3) & ~size_t(3);
    }
    Fail("a text without an end", at);
  }
  void Value(uint8_t type, uint32_t value, int depth) const {
    if (depth > kDeepest) Fail("a value inside too many others", value);
    if (type == kStruct || ((type & 0x20) && value != kUnset)) {
      Struct(value, depth);
    } else if (type == kArray) {
      Array(value, depth);
    }
  }
  void Struct(uint32_t at, int depth) const {
    if (Word(at) != 0x100) Fail("a struct without its head", at);
    for (uint32_t c = Word(size_t(at) + 4); c != 0;) {
      const uint8_t type = uint8_t(Word(c) >> 8);
      const uint32_t value = Word(size_t(c) + 8), next = Word(size_t(c) + 12);
      if (type == kText || type == kWideText) {
        // As the game does: the text's size counted from the component's end, wherever the text is. The last
        // component's is compared with nothing, and the game plays such a song.
        if (next != 0 && next != size_t(c) + 16 + TextRoom(type, value)) {
          Fail("a component that is not behind the text before it", next);
        }
      } else {
        Value(type, value, depth + 1);
      }
      if (next != 0 && next <= c) Fail("a component before the one that leads to it", next);
      c = next;
    }
  }
  void Array(uint32_t at, int depth) const {
    const uint8_t type = uint8_t(Word(at) >> 8);
    const uint32_t count = Word(size_t(at) + 4);
    if (type != kStruct && type != kArray) return;
    const uint32_t first = count ? Word(size_t(at) + 8) : 0;
    for (uint32_t i = 0; i < count; ++i) {
      Value(type, count == 1 ? first : Word(size_t(first) + size_t(i) * 4), depth + 1);
    }
  }

  std::span<const uint8_t> data_;
  mutable uint32_t item_ = 0;
};

uint32_t Word(std::span<const uint8_t> b, size_t at) {
  return uint32_t(b[at]) << 24 | uint32_t(b[at + 1]) << 16 | uint32_t(b[at + 2]) << 8 | b[at + 3];
}

}  // namespace

std::string ChartFault(std::span<const uint8_t> pak) {
  for (size_t at = 0;;) {
    if (at > pak.size() || pak.size() - at < 32) return "its list of files has no end";
    const uint32_t kind = Word(pak, at);
    if (kind == kLast || kind == kLastOld) return {};
    const size_t start = at + Word(pak, at + 4), size = Word(pak, at + 8);
    if (start > pak.size() || pak.size() - start < size) return "a file past the pak's end";
    if (kind == kQbKind) {
      try {
        Qb(pak.subspan(start, size)).Check();
      } catch (const Fault& fault) {
        return fault.what();
      }
    }
    at += 32 + (Word(pak, at + 28) & 0x20 ? 160 : 0);
  }
}

}  // namespace ghwor
