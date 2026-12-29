#include "save.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

// Every key the firmware persists. Adding one here is the whole job of adding
// it to the backup; save_test fails if a key exists in NVS and not in this list.
const SaveField SAVE_FIELDS[] = {
  // the creature
  { "init", SK_BOOL },  { "full", SK_U8 },    { "joy", SK_U8 },
  { "ene", SK_U8 },     { "hyg", SK_U8 },     { "poop", SK_U8 },
  { "wgt", SK_U8 },     { "age", SK_U32 },    { "dexn", SK_I16 },
  { "eggT2", SK_I16 },  { "crack", SK_U8 },   { "mist", SK_U8 },
  { "sleep", SK_BOOL }, { "lend", SK_U8 },    { "seen", SK_U32 },
  { "bond", SK_U8 },    { "nick", SK_STR },   { "froz", SK_BOOL },
  // individual values and training
  { "ivat", SK_U8 },    { "ivdf", SK_U8 },    { "ivsp", SK_U8 },
  { "ivhp", SK_U8 },    { "tatk", SK_U8 },    { "tdef", SK_U8 },
  { "tspe", SK_U8 },
  { "mast", SK_BYTES }, { "star", SK_BYTES },
  { "xp", SK_U32 },     { "xpt", SK_U16 },    { "xpd", SK_U32 },
  { "drk", SK_U8 },     { "drkd", SK_U32 },
  { "stp", SK_U32 },    { "stpd", SK_U32 },   { "trt", SK_U8 },     { "find", SK_BYTES },
  // moves
  { "mvs", SK_BYTES },  { "mvlv", SK_U8 },
  // flags
  { "bk", SK_BOOL },    { "shy", SK_BOOL },   { "eshy", SK_BOOL },
  { "stpk", SK_BOOL },  { "evop", SK_U8 },    { "slpa", SK_U8 },    { "rtpn", SK_BOOL },
  // the player: outlives every creature, which is exactly why it must be here
  { "tnam", SK_STR },   { "avtr", SK_U8 },    { "badg", SK_U16 },
  { "reg", SK_U8 },     { "eggR", SK_BYTES },
  { "badgX", SK_BYTES },{ "badhX", SK_BYTES },
  { "badh", SK_U16 },   { "dexreg", SK_BYTES }, { "dexsh", SK_BYTES },
  { "strk", SK_U16 },   { "bstrk", SK_U16 },  { "cday", SK_U32 },
  { "medal", SK_U16 },  { "tmedal", SK_U16 }, { "mstone", SK_U16 },
  { "ghi", SK_U16 },    { "shi", SK_U16 },    { "qhi", SK_U16 },
  { "mghi", SK_BYTES },
  // the banked creatures
  { "endk", SK_U8 },    { "endm", SK_BYTES },   // one still waiting for a slot
  { "party", SK_BYTES }, { "box", SK_BYTES }, { "frnd", SK_BYTES },
  { "fard", SK_U32 },    { "life", SK_BYTES },  { "misn", SK_BYTES },   // NOT "swpj": it lives only during a swap
  // settings, so a restored device plays the way it did
  { "lang", SK_U8 },    { "snd", SK_BOOL },   { "vol", SK_U8 },
  { "call", SK_BOOL },
};
const uint16_t SAVE_FIELD_COUNT = sizeof(SAVE_FIELDS) / sizeof(SAVE_FIELDS[0]);

#define MAX_VAL 768        // the resting lives are the largest, at 24 records of 32

static uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= (uint16_t)p[i] << 8;
    for (int b = 0; b < 8; b++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021)
                                                : (uint16_t)(c << 1);
  }
  return c;
}

static uint8_t widthOf(uint8_t kind) {
  switch (kind) {
    case SK_U8: case SK_I8: case SK_BOOL: return 1;
    case SK_U16: case SK_I16: return 2;
    case SK_U32: return 4;
    default: return 0;               // variable
  }
}

// Reads one field out of NVS. Returns its length, or -1 if the key is absent --
// absent is normal (a fresh save has no party) and is simply left out.
static int readField(Preferences &p, const SaveField &f, uint8_t *val) {
  if (!p.isKey(f.key)) return -1;
  switch (f.kind) {
    case SK_U8:   val[0] = p.getUChar(f.key, 0); return 1;
    case SK_I8:   val[0] = (uint8_t)p.getChar(f.key, 0); return 1;
    case SK_BOOL: val[0] = p.getBool(f.key, false) ? 1 : 0; return 1;
    case SK_U16: { uint16_t v = p.getUShort(f.key, 0); memcpy(val, &v, 2); return 2; }
    case SK_I16: { int16_t v = p.getShort(f.key, 0); memcpy(val, &v, 2); return 2; }
    case SK_U32: { uint32_t v = p.getUInt(f.key, 0); memcpy(val, &v, 4); return 4; }
    case SK_BYTES: {
      size_t n = p.getBytesLength(f.key);
      if (n > MAX_VAL) return -1;
      p.getBytes(f.key, val, n);
      return (int)n;
    }
    case SK_STR: {
      char tmp[64] = {0};
      p.getString(f.key, tmp, sizeof(tmp));
      size_t n = strlen(tmp);
      memcpy(val, tmp, n);
      return (int)n;
    }
  }
  return -1;
}

static void writeField(Preferences &p, const SaveField &f,
                       const uint8_t *val, uint16_t n) {
  switch (f.kind) {
    case SK_U8:   if (n == 1) p.putUChar(f.key, val[0]); break;
    case SK_I8:   if (n == 1) p.putChar(f.key, (int8_t)val[0]); break;
    case SK_BOOL: if (n == 1) p.putBool(f.key, val[0] != 0); break;
    case SK_U16:  if (n == 2) { uint16_t v; memcpy(&v, val, 2); p.putUShort(f.key, v); } break;
    case SK_I16:  if (n == 2) { int16_t v; memcpy(&v, val, 2); p.putShort(f.key, v); } break;
    case SK_U32:  if (n == 4) { uint32_t v; memcpy(&v, val, 4); p.putUInt(f.key, v); } break;
    case SK_BYTES: if (n) p.putBytes(f.key, val, n); break;
    case SK_STR: {
      char tmp[64] = {0};
      if (n >= sizeof(tmp)) return;
      memcpy(tmp, val, n);
      tmp[n] = 0;
      p.putString(f.key, tmp);
      break;
    }
  }
}

size_t saveExport(uint8_t *out, size_t cap) {
  if (cap < SAVE_HDR + 2) return 0;
  Preferences p;
  p.begin("tamapoke", true);
  size_t at = SAVE_HDR;
  uint16_t count = 0;
  uint8_t val[MAX_VAL];
  for (uint16_t i = 0; i < SAVE_FIELD_COUNT; i++) {
    const SaveField &f = SAVE_FIELDS[i];
    int n = readField(p, f, val);
    if (n < 0) continue;             // absent: nothing to back up
    size_t klen = strlen(f.key);
    if (klen > 15) continue;         // NVS keys cannot be longer anyway
    if (at + 1 + klen + 1 + 2 + (size_t)n + 2 > cap) { p.end(); return 0; }
    out[at++] = (uint8_t)klen;
    memcpy(out + at, f.key, klen); at += klen;
    out[at++] = f.kind;
    out[at++] = (uint8_t)(n & 0xFF);
    out[at++] = (uint8_t)(n >> 8);
    memcpy(out + at, val, (size_t)n); at += (size_t)n;
    count++;
  }
  p.end();
  out[0] = SAVE_MAGIC0; out[1] = SAVE_MAGIC1;
  out[2] = SAVE_MAGIC2; out[3] = SAVE_MAGIC3;
  out[4] = SAVE_VERSION;
  out[5] = (uint8_t)(count & 0xFF);
  out[6] = (uint8_t)(count >> 8);
  out[7] = 0;
  uint16_t c = crc16(out, at);
  out[at++] = (uint8_t)(c & 0xFF);
  out[at++] = (uint8_t)(c >> 8);
  return at;
}

// Looks a key up in the table. An unknown key is skipped rather than trusted:
// the kind on the wire decides nothing, the table does.
static const SaveField *fieldFor(const char *key, uint8_t kind) {
  for (uint16_t i = 0; i < SAVE_FIELD_COUNT; i++)
    if (SAVE_FIELDS[i].kind == kind && !strcmp(SAVE_FIELDS[i].key, key))
      return &SAVE_FIELDS[i];
  return nullptr;
}

// Proves the whole blob parses, without writing anything.
static bool saveValid(const uint8_t *in, size_t n) {
  if (n < SAVE_HDR + 2) return false;
  if (in[0] != SAVE_MAGIC0 || in[1] != SAVE_MAGIC1 ||
      in[2] != SAVE_MAGIC2 || in[3] != SAVE_MAGIC3) return false;
  if (in[4] != SAVE_VERSION) return false;
  uint16_t count = (uint16_t)in[5] | ((uint16_t)in[6] << 8);
  uint16_t want = (uint16_t)in[n - 2] | ((uint16_t)in[n - 1] << 8);
  if (crc16(in, n - 2) != want) return false;

  // PASS ONE: walk the whole thing and prove it parses. Nothing is written
  // yet -- a restore that fell over halfway would leave a save that is neither
  // the old one nor the new one, which is the one outcome worse than no backup.
  size_t at = SAVE_HDR;
  uint16_t seen = 0;
  while (at + 4 <= n - 2) {
    uint8_t klen = in[at];
    if (!klen || klen > 15 || at + 1 + klen + 3 > n - 2) return false;
    size_t vat = at + 1 + klen;
    uint8_t kind = in[vat];
    uint16_t vlen = (uint16_t)in[vat + 1] | ((uint16_t)in[vat + 2] << 8);
    if (vlen > MAX_VAL) return false;
    if (vat + 3 + vlen > n - 2) return false;
    uint8_t w = widthOf(kind);
    if (w && vlen != w) return false;          // a scalar of the wrong width
    at = vat + 3 + vlen;
    seen++;
  }
  return at == n - 2 && seen == count;
}

int savePeek(const uint8_t *in, size_t n, const char *key, void *out, size_t cap) {
  if (!saveValid(in, n)) return -1;
  for (size_t at = SAVE_HDR; at + 4 <= n - 2;) {
    uint8_t klen = in[at];
    size_t vat = at + 1 + klen;
    uint16_t vlen = (uint16_t)in[vat + 1] | ((uint16_t)in[vat + 2] << 8);
    if (klen == strlen(key) && !memcmp(in + at + 1, key, klen)) {
      if (vlen > cap) return -1;
      memcpy(out, in + vat + 3, vlen);
      return vlen;
    }
    at = vat + 3 + vlen;
  }
  return -1;
}

bool saveImport(const uint8_t *in, size_t n) {
  if (!saveValid(in, n)) return false;
  SaveTxn txn;       // cut off in here, the board goes back to what it had

  // PASS TWO: it parses, so commit. Cleared first, or keys the backup does not
  // contain would survive from whatever save happened to be on the device.
  Preferences p;
  p.begin("tamapoke", false);
  p.clear();
  size_t at = SAVE_HDR;
  while (at + 4 <= n - 2) {
    uint8_t klen = in[at];
    char key[16] = {0};
    memcpy(key, in + at + 1, klen);
    size_t vat = at + 1 + klen;
    uint8_t kind = in[vat];
    uint16_t vlen = (uint16_t)in[vat + 1] | ((uint16_t)in[vat + 2] << 8);
    const SaveField *f = fieldFor(key, kind);
    if (f) writeField(p, *f, in + vat + 3, vlen);
    at = vat + 3 + vlen;
  }
  p.end();
  return true;
}

// ---------- the ring ----------

struct SlotHdr {
  uint32_t magic, seq, check;      // check = ~(magic ^ seq): a half-written one is void
};
#define RING_MAGIC 0x474E5254u     // "TRNG"
#define SLOT_BODY 16               // u32 length, then the exported save

static const SaveFlash *ring = nullptr;
static uint8_t *ringBuf = nullptr;
static uint32_t ringSlots = 0, ringSeq = 0, ringAt = 0;
static uint8_t txnDepth = 0;
static bool txnOpen = false;

bool saveRingOn() { return ring != nullptr; }

static bool slotHeader(uint32_t slot, uint32_t *seq) {
  SlotHdr h;
  if (!ring->read(slot * SAVE_SLOT, &h, sizeof(h))) return false;
  if (h.magic != RING_MAGIC || h.check != ~(h.magic ^ h.seq)) return false;
  *seq = h.seq;
  return true;
}

// The save behind a slot's header into ringBuf. 0 if it is not whole.
static size_t slotBody(uint32_t slot) {
  uint32_t n = 0;
  if (!ring->read(slot * SAVE_SLOT + SLOT_BODY, &n, 4)) return 0;
  if (n < SAVE_HDR + 2 || n > SAVE_MAX_BYTES) return 0;
  if (!ring->read(slot * SAVE_SLOT + SLOT_BODY + 4, ringBuf, n)) return 0;
  return saveValid(ringBuf, n) ? n : 0;
}

static bool ringOpenNext() {
  uint32_t slot = (ringAt + 1) % ringSlots;
  SlotHdr h = { RING_MAGIC, ringSeq + 1, ~(RING_MAGIC ^ (ringSeq + 1)) };
  if (!ring->erase(slot * SAVE_SLOT, SAVE_SLOT)) return false;
  if (!ring->write(slot * SAVE_SLOT, &h, sizeof(h))) return false;
  ringAt = slot;
  ringSeq++;
  return true;
}

static bool ringFill() {
  uint32_t n = (uint32_t)saveExport(ringBuf, SAVE_MAX_BYTES);
  uint32_t at = ringAt * SAVE_SLOT + SLOT_BODY;
  if (!n || !ring->write(at + 4, ringBuf, n) || !ring->write(at, &n, 4)) return false;
  return slotBody(ringAt) == n;
}

SaveTxn::SaveTxn() {
  if (txnDepth++ || !ring) return;
  txnOpen = ringOpenNext();
}

SaveTxn::~SaveTxn() {
  if (--txnDepth || !txnOpen) return;
  txnOpen = false;
  if (ringFill()) return;
  // The save itself is written. A slot left half done would undo it at the next
  // start, so try the next one, and failing that take the header away.
  uint32_t bad = ringAt;
  if (ringOpenNext() && ringFill()) return;
  ring->erase(bad * SAVE_SLOT, SAVE_SLOT);
  ring->erase(ringAt * SAVE_SLOT, SAVE_SLOT);
  Serial.println("save ring: write FAILED");
}

static bool saveExists() {
  Preferences p;
  return p.begin("tamapoke", true) && p.getBool("init", false);
}

SaveBoot saveRingBegin(const SaveFlash *f) {
  ring = nullptr;
  txnDepth = 0;
  txnOpen = false;
  ringSlots = ringSeq = ringAt = 0;
  if (!f || f->size < 3 * SAVE_SLOT) return SB_NOTHING;
  if (!ringBuf) ringBuf = (uint8_t *)ps_malloc(SAVE_MAX_BYTES);
  if (!ringBuf) return SB_NOTHING;
  ring = f;
  ringSlots = f->size / SAVE_SLOT;

  // The newest header, and the newest slot that is whole
  bool any = false;
  for (uint32_t i = 0; i < ringSlots; i++) {
    uint32_t q;
    if (slotHeader(i, &q) && (!any || q > ringSeq)) { any = true; ringSeq = q; ringAt = i; }
  }
  if (!any) {
    ringAt = ringSlots - 1;
    if (saveExists()) { SaveTxn first; }      // a save from before there was a ring
    return SB_NOTHING;
  }
  const bool cut = slotBody(ringAt) == 0;
  if (!cut && saveExists()) return SB_FINE;

  uint32_t bestSeq = 0, best = ringSlots;
  for (uint32_t i = 0; i < ringSlots; i++) {
    uint32_t q;
    if (slotHeader(i, &q) && (best == ringSlots || q > bestSeq) && slotBody(i)) {
      best = i;
      bestSeq = q;
    }
  }
  if (best == ringSlots) {
    if (saveExists()) { SaveTxn first; }
    return SB_STUCK;
  }
  size_t n = slotBody(best);
  // saveImport opens a slot, writes the save and closes the slot: cut off again
  // in here, the next start finds the same whole slot and does this over. The
  // blob is in ringBuf, which closing reuses, but only after it has been read.
  if (!saveImport(ringBuf, n)) return SB_STUCK;
  return cut ? SB_ROLLED_BACK : SB_BROUGHT_BACK;
}

void saveRingErase() {
  if (!ring) return;
  // Newest last: cut off half way, what is left is still the latest save
  for (uint32_t i = 1; i <= ringSlots; i++)
    ring->erase((ringAt + i) % ringSlots * SAVE_SLOT, SAVE_SLOT);
  txnOpen = false;                   // nothing to close any more
}
