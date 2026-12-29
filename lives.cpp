#include "lives.h"
#include <Preferences.h>
#include <string.h>
#include "pet.h"
#include "save.h"

Lives lives;

void Lives::begin() {
  for (Life &l : s) l = Life();
  opened = true;
  Preferences p;
  if (!p.begin("tamapoke", true)) return;
  if (p.getBytesLength("life") == sizeof(s)) p.getBytes("life", s, sizeof(s));
  p.end();
}

bool Lives::save() {
  if (!opened) return false;
  SaveTxn txn;
  Preferences p;
  if (!p.begin("tamapoke", false)) return false;
  bool ok = p.putBytes("life", s, sizeof(s)) == sizeof(s);
  p.end();
  return ok;
}

// Both the species and the level have to match, so a record left behind by a party
// that changed under another firmware is never given to somebody else.
const Life *Lives::of(int slot) const {
  const PartyMon *m = Friends::at(slot);
  if (!m || s[slot].dex != m->dex) return nullptr;
  uint32_t lv = 1 + (s[slot].age + s[slot].xp) / MINUTES_PER_LEVEL;
  return (lv > MAX_LEVEL ? MAX_LEVEL : lv) == m->level ? &s[slot] : nullptr;
}

void Lives::cleared(int slot) {
  if (!opened || slot < 0 || slot >= FR_SLOTS || !s[slot].dex) return;
  s[slot] = Life();
  save();
}

void Lives::swapped(int a, int b) {
  if (!opened || a < 0 || b < 0 || a >= FR_SLOTS || b >= FR_SLOTS) return;
  if (!s[a].dex && !s[b].dex) return;
  Life t = s[a];
  s[a] = s[b];
  s[b] = t;
  save();
}

void Lives::shiftDays(int32_t days) {
  if (!opened || !days) return;
  bool any = false;
  for (Life &l : s) {
    if (!l.dex) continue;
    if (l.xpDay) l.xpDay += days;
    if (l.careDay) l.careDay += days;
    any = true;
  }
  if (any) save();
}

// ---------- the swap ----------

// A swap writes the party, the lives, the friendships and the pet, and a power cut
// between two of those would lose one creature and keep the other twice. So all of
// it goes into one key first, and swapResume() does the whole thing over if that key
// is still there at the next start. Doing it twice gives the same result.
// With the ring (save.h) the SaveTxn already undoes a swap cut short, and the key
// goes with it; the key is for a board whose ring is missing or will not take a write.
struct SwapLog {
  uint8_t slot = 0, hasLife = 0;
  PartyMon in, out;
  Life inLife, outLife;
};
static const char *const JOURNAL = "swpj";

bool gSwapCut = false;         // tests: stop right after the journal, as a power cut would

static void apply(Pet &p, const SwapLog &g) {
  party.slots[g.slot] = g.out;
  party.save();
  lives.s[g.slot] = g.outLife;
  lives.save();
  friends.traded(g.slot);
  p.reviveFrom(g.in, g.hasLife ? &g.inLife : nullptr);      // saves the pet
}

static void closeJournal(Preferences &j) {
  j.remove(JOURNAL);
  // If it would not go, make it useless: replayed later it would undo real play
  if (j.isKey(JOURNAL)) j.putBytes(JOURNAL, "", 1);
}

bool canSwap(const Pet &p, int slot) {
  return slot >= 0 && slot < PARTY_SLOTS && !party.slots[slot].empty() && !p.isEgg() &&
         !p.awaitingStarter() && !p.sleeping && !p.evolving() && p.ceremony == CER_NONE &&
         p.endedKind == CER_NONE;
}

bool swapWithParty(Pet &p, int slot) {
  if (!canSwap(p, slot)) return false;
  SwapLog g;
  g.slot = (uint8_t)slot;
  g.in = party.slots[slot];
  if (const Life *l = lives.of(slot)) { g.hasLife = 1; g.inLife = *l; }
  p.restInto(g.out, g.outLife);
  SaveTxn txn;
  Preferences j;
  bool open = j.begin("tamapoke", false);
  if (open) j.putBytes(JOURNAL, &g, sizeof(g));
  if (gSwapCut) return true;
  apply(p, g);
  if (open) { closeJournal(j); j.end(); }
  return true;
}

void swapResume(Pet &p) {
  Preferences j;
  if (!j.begin("tamapoke", false)) return;
  if (j.isKey(JOURNAL)) {
    SwapLog g;
    if (j.getBytesLength(JOURNAL) == sizeof(g) && j.getBytes(JOURNAL, &g, sizeof(g)) == sizeof(g) &&
        g.slot < PARTY_SLOTS && g.in.dex >= 1 && g.in.dex <= DEX_COUNT &&
        g.out.dex >= 1 && g.out.dex <= DEX_COUNT) {
      SaveTxn txn;
      apply(p, g);
      Serial.println("swap: finished after a power cut");
    }
    closeJournal(j);
  }
  j.end();
}
