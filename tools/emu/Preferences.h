// In-memory NVS, persisted to a file so the pet survives between runs.
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

typedef std::map<std::string, std::vector<uint8_t>> NvsStore;
inline NvsStore &nvs() { static NvsStore s; return s; }
void nvsLoad(const char *path);
void nvsSave(const char *path);

// HANDLES ARE MODELLED, because the save was once lost through one. On a board
// Preferences is a bare handle number plus a "started" flag, with a compiler-made
// copy constructor and a destructor that calls end(). Copy one, let the copy go
// out of scope, and the ORIGINAL's handle is closed: from then on every put is
// refused with an error nobody reads. The stub used to accept writes through
// anything, so nothing here could see that. See squadcopy_test.
// Never freed: the sketch's global Pet and Party close their handles on exit.
inline std::set<uint32_t> &nvsOpen() { static auto *s = new std::set<uint32_t>; return *s; }

inline bool g_nvsFull = false;     // a test sets it: flash that refuses every write

// The power going out: with g_power at n, n more flash writes happen and none
// after that. The code carries on, as if on a board that is already dead; the
// test then "starts" it again. -1 is mains. powercut_test cuts at every one.
inline long g_power = -1;
inline bool powerOp() {            // false: this write never reached the flash
  if (g_power < 0) return true;
  if (!g_power) return false;
  g_power--;
  return true;
}

class Preferences {
  uint32_t _handle = 0;
  bool _started = false;
  bool _readOnly = false;
  bool live() const { return _started && nvsOpen().count(_handle); }
  bool canPut() const { return live() && !_readOnly && !g_nvsFull; }
  // The board does not write a value that is already there
  void store(const char *k, const std::vector<uint8_t> &v) {
    auto i = kv.find(k);
    if (i != kv.end() && i->second == v) return;
    if (powerOp()) kv[k] = v;
  }
public:
  NvsStore &kv = nvs();
  Preferences() {}
  Preferences(const Preferences &) = default;      // as on the board: shares the handle
  Preferences &operator=(const Preferences &o) {   // (kv is a reference: spelled out)
    _handle = o._handle; _started = o._started; _readOnly = o._readOnly; return *this;
  }
  ~Preferences() { end(); }
  bool begin(const char *, bool ro = false) {
    if (_started) return false;
    static uint32_t next = 0;
    _handle = ++next;
    nvsOpen().insert(_handle);
    _readOnly = ro;
    return _started = true;
  }
  void end() {
    if (!_started) return;
    nvsOpen().erase(_handle);
    _started = false;
  }
  bool clear() { if (!canPut()) return false;
    while (!kv.empty()) { if (!powerOp()) return true; kv.erase(kv.begin()); }
    return true; }
  bool remove(const char *k) { return canPut() && powerOp() && kv.erase(k) != 0; }
  bool isKey(const char *k) { return live() && kv.count(k) != 0; }

  template <typename T> size_t putT(const char *k, T v) {
    if (!canPut()) return 0;
    std::vector<uint8_t> b(sizeof(T));
    memcpy(b.data(), &v, sizeof(T));
    store(k, b);
    return sizeof(T);
  }
  template <typename T> T getT(const char *k, T d) {
    if (!live()) return d;
    auto it = kv.find(k);
    if (it == kv.end() || it->second.size() != sizeof(T)) return d;
    T v; memcpy(&v, it->second.data(), sizeof(T)); return v;
  }
  size_t putUChar(const char *k, uint8_t v) { return putT(k, v); }
  uint8_t getUChar(const char *k, uint8_t d = 0) { return getT(k, d); }
  size_t putChar(const char *k, int8_t v) { return putT(k, v); }
  int8_t getChar(const char *k, int8_t d = 0) { return getT(k, d); }
  size_t putBool(const char *k, bool v) { return putT(k, v); }
  bool getBool(const char *k, bool d = false) { return getT(k, d); }
  size_t putUInt(const char *k, uint32_t v) { return putT(k, v); }
  uint32_t getUInt(const char *k, uint32_t d = 0) { return getT(k, d); }
  size_t putShort(const char *k, int16_t v) { return putT(k, v); }
  int16_t getShort(const char *k, int16_t d = 0) { return getT(k, d); }
  size_t putUShort(const char *k, uint16_t v) { return putT(k, v); }
  uint16_t getUShort(const char *k, uint16_t d = 0) { return getT(k, d); }
  size_t putBytes(const char *k, const void *p, size_t n) {
    if (!canPut()) return 0;
    const uint8_t *b = (const uint8_t *)p;
    store(k, std::vector<uint8_t>(b, b + n));
    return n;
  }
  // Size of a stored blob, 0 if absent. The firmware uses it to tell an
  // old, shorter record layout from the current one (see Party::begin).
  size_t getBytesLength(const char *k) {
    if (!live()) return 0;
    auto it = kv.find(k);
    return it == kv.end() ? 0 : it->second.size();
  }
  // MATCHES THE HARDWARE, which is not the obvious behaviour. Arduino's
  // Preferences::getBytes reads the stored length first and, if it is LARGER
  // than the caller's buffer, logs and returns 0 WITHOUT COPYING ANYTHING:
  //
  //     if (len > maxLen) { log_e("not enough space in buffer"); return 0; }
  //
  // This stub used to truncate instead -- copying the first n bytes -- which is
  // the friendlier behaviour and made a whole class of save loss invisible here.
  // Flashing a build with a SMALLER DEX_COUNT over a newer save leaves dexReg,
  // the badge arrays and eggByRegion at their zero initialiser on a real board,
  // while every test on this stub happily read a sane prefix and passed.
  size_t getBytes(const char *k, void *p, size_t n) {
    if (!live()) return 0;
    auto it = kv.find(k);
    if (it == kv.end()) return 0;
    if (it->second.size() > n) return 0;      // hardware copies nothing here
    memcpy(p, it->second.data(), it->second.size());
    return it->second.size();
  }
  size_t putString(const char *k, const char *v) {
    if (!canPut()) return 0;
    store(k, std::vector<uint8_t>(v, v + strlen(v) + 1));
    return strlen(v);
  }
  size_t getString(const char *k, char *out, size_t n) {
    auto it = kv.find(k);
    if (!live() || it == kv.end()) { if (n) out[0] = 0; return 0; }
    size_t c = it->second.size() < n ? it->second.size() : n - 1;
    memcpy(out, it->second.data(), c);
    out[c ? c - 1 : 0] = 0;
    return c;
  }
};
