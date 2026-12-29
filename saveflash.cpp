// The spare saves' flash partition ("gamesave" in partitions.csv), for save.cpp.
#include "save.h"
#include <esp_partition.h>

static const esp_partition_t *part = nullptr;

static bool rd(uint32_t at, void *d, size_t n) { return esp_partition_read(part, at, d, n) == ESP_OK; }
static bool wr(uint32_t at, const void *s, size_t n) { return esp_partition_write(part, at, s, n) == ESP_OK; }
static bool er(uint32_t at, size_t n) { return esp_partition_erase_range(part, at, n) == ESP_OK; }

// Null on a board built with another partition table: the ring stays off.
const SaveFlash *saveFlashPartition() {
  static SaveFlash f = { 0, rd, wr, er };
  part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)0x40,
                                  "gamesave");
  if (!part) return nullptr;
  f.size = part->size;
  return &f;
}
