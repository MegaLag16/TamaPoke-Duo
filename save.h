#pragma once
#include <stdint.h>
#include <stddef.h>

// A whole-save backup, over the serial console.
//
// A run is weeks of real time living in one NVS partition, and there is now a
// lot in it: the creature, the party, the box, both badge ladders, the Pokedex,
// the streak, the trainer name. Nothing could get it back out.
//
// The backup is KEY-DRIVEN, not a struct of fields. SAVE_FIELDS lists every key
// the firmware stores along with its type, and both directions walk that one
// table through the ordinary Preferences API -- which means the identical code
// runs on the board and in the emulator, so all of it is testable here. An
// explicit struct would have been a second description of the save that drifts
// the moment somebody adds a field; `save_test` compares the table against the
// keys actually present after a save, so forgetting to add one fails a test
// rather than silently dropping it from everyone's backup.

#define SAVE_MAGIC0 'T'
#define SAVE_MAGIC1 'K'
#define SAVE_MAGIC2 'P'
#define SAVE_MAGIC3 'S'
#define SAVE_VERSION 1
#define SAVE_HDR 8

enum SaveKind : uint8_t {
  SK_U8 = 1, SK_I8, SK_BOOL, SK_U16, SK_I16, SK_U32, SK_BYTES, SK_STR,
};

struct SaveField {
  const char *key;
  uint8_t kind;
};
extern const SaveField SAVE_FIELDS[];
extern const uint16_t SAVE_FIELD_COUNT;

// Serialises the live save. Returns the number of bytes written, or 0 if it
// would not fit in cap.
size_t saveExport(uint8_t *out, size_t cap);

// Restores one. VALIDATES THE WHOLE BLOB FIRST and only then touches NVS: a
// half-applied restore over a good save would be worse than no backup at all.
// Returns false and changes nothing if the blob is not ours, is the wrong
// version, or fails its checksum. The caller must reload afterwards.
bool saveImport(const uint8_t *in, size_t n);

// The most a whole save may take. Every buffer that holds one is this size, and
// the ring below has room for exactly this much. save_test fails with a margin.
#define SAVE_MAX_BYTES 6144

// Reads one field out of an exported save without restoring it. Returns its
// length, or -1 if the blob is not valid or does not have it.
int savePeek(const uint8_t *in, size_t n, const char *key, void *out, size_t cap);

// ---------------------------------------------------------------------------
// The ring of spare saves, in a flash partition of its own.
//
// Each NVS key is written safely, but a save is about eighty of them. Power cut
// half way used to leave some new and some old: a creature gone from the box and
// not yet in the party, say. So every group of writes that belongs together is
// wrapped in a SaveTxn:
//
//     SaveTxn txn;
//     party.save();
//     party.boxSave();
//
// Opening one writes a header into the next slot of the ring. Closing it writes
// the whole save, as exported, behind that header. At boot, a newest slot with a
// header and no whole save behind it means the power went in the middle: the
// save goes back to the slot before. An NVS that was lost altogether comes back
// the same way. They nest; only the outermost one counts.
//
// A lone key on its own (language, volume) needs none of this.

struct SaveFlash {               // the partition, or a stand-in for the tests
  uint32_t size;
  bool (*read)(uint32_t at, void *dst, size_t n);
  bool (*write)(uint32_t at, const void *src, size_t n);
  bool (*erase)(uint32_t at, size_t n);     // whole 4 KB sectors, to 0xFF
};
#define SAVE_SLOT 8192

enum SaveBoot : uint8_t {
  SB_NOTHING = 0,    // no ring, or nothing in it yet
  SB_FINE,           // the last save was finished
  SB_ROLLED_BACK,    // it was not: back to the one before
  SB_BROUGHT_BACK,   // the save was gone, and came back from the ring
  SB_STUCK,          // a save was cut short and there is no older one
};
const SaveFlash *saveFlashPartition();       // saveflash.cpp; null without one
// Before anything reads the save. Null, or a partition that is not there, turns
// the ring off and the game saves as it always did.
SaveBoot saveRingBegin(const SaveFlash *f);
bool saveRingOn();
void saveRingErase();            // for starting over, or the old game would come back

struct SaveTxn {
  SaveTxn();
  ~SaveTxn();
  SaveTxn(const SaveTxn &) = delete;
  SaveTxn &operator=(const SaveTxn &) = delete;
};
