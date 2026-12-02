#include "game/save.h"

namespace game::save {
namespace {

constexpr uint32_t kMagic = 0x504B4754;  // "PKGT"
constexpr size_t kHeaderSize = 6;         // magic + version
constexpr size_t kChecksumAt = kSize - 4;

uint32_t fnv1a(const uint8_t* data, size_t len) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < len; ++i) h = (h ^ data[i]) * 16777619u;
  return h;
}

class Writer {
 public:
  explicit Writer(uint8_t* buf) : buf_(buf) {}
  void u8(uint8_t v) { buf_[pos_++] = v; }
  void u16(uint16_t v) { put(v, 2); }
  void u32(uint32_t v) { put(v, 4); }
  void i32(int32_t v) { put(uint32_t(v), 4); }
  void i64(int64_t v) { put(uint64_t(v), 8); }
  size_t pos() const { return pos_; }

 private:
  void put(uint64_t v, int bytes) {
    for (int i = 0; i < bytes; ++i) buf_[pos_++] = uint8_t(v >> (8 * i));
  }
  uint8_t* buf_;
  size_t pos_ = 0;
};

class Reader {
 public:
  explicit Reader(const uint8_t* buf) : buf_(buf) {}
  uint8_t u8() { return buf_[pos_++]; }
  uint16_t u16() { return uint16_t(get(2)); }
  uint32_t u32() { return uint32_t(get(4)); }
  int32_t i32() { return int32_t(uint32_t(get(4))); }
  int64_t i64() { return int64_t(get(8)); }

 private:
  uint64_t get(int bytes) {
    uint64_t v = 0;
    for (int i = 0; i < bytes; ++i) v |= uint64_t(buf_[pos_++]) << (8 * i);
    return v;
  }
  const uint8_t* buf_;
  size_t pos_ = 0;
};

void readV1(Reader& r, State& s) {
  s.birth = r.i64();
  s.lastTick = r.i64();
  for (auto& g : s.gauges) g = r.i32();
  s.relation = r.u8();
  s.accessories = r.u8();
  s.sleepHour = r.u8();
  s.wakeHour = r.u8();
  s.napping = r.u8() != 0;
  s.napStart = r.i64();
  s.lastCaress = r.i64();
  s.caressesWhileSulking = r.u8();
  for (auto& a : s.lastAlert) a = r.i64();
  for (auto& m : s.minutesAtZero) m = r.u16();
  s.currentDay = r.i32();
  s.dayHealthy = r.u8() != 0;
}

}  // namespace

void encode(const State& s, uint8_t (&out)[kSize]) {
  for (auto& b : out) b = 0;
  Writer w(out);
  w.u32(kMagic);
  w.u16(kVersion);
  w.i64(s.birth);
  w.i64(s.lastTick);
  for (auto g : s.gauges) w.i32(g);
  w.u8(s.relation);
  w.u8(s.accessories);
  w.u8(s.sleepHour);
  w.u8(s.wakeHour);
  w.u8(s.napping ? 1 : 0);
  w.i64(s.napStart);
  w.i64(s.lastCaress);
  w.u8(s.caressesWhileSulking);
  for (auto a : s.lastAlert) w.i64(a);
  for (auto m : s.minutesAtZero) w.u16(m);
  w.i32(s.currentDay);
  w.u8(s.dayHealthy ? 1 : 0);

  Writer tail(out + kChecksumAt);
  tail.u32(fnv1a(out, kChecksumAt));
}

LoadResult decode(const uint8_t (&in)[kSize], State& out) {
  Reader tail(in + kChecksumAt);
  if (tail.u32() != fnv1a(in, kChecksumAt)) return LoadResult::Corrupt;

  Reader r(in);
  if (r.u32() != kMagic) return LoadResult::Corrupt;
  const uint16_t version = r.u16();

  // One case per version ever shipped; older ones read their layout then migrate forward.
  switch (version) {
    case 1:
      readV1(r, out);
      return LoadResult::Ok;
    default:
      return LoadResult::UnknownVersion;
  }
}

static_assert(kHeaderSize + 8 + 8 + 4 * kGaugeCount + 5 + 8 + 8 + 1 + 8 * kGaugeCount + 2 * kGaugeCount + 4 + 1 <=
                  kChecksumAt,
              "save layout overflows its slot");

}  // namespace game::save
