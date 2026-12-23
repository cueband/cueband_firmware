#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include "SymptomController.h"

#include <littlefs/lfs.h>

using namespace Pinetime::Controllers;

SymptomController::SymptomController(FS& fs)
  : fs {fs} {
}

void SymptomController::Init() {
  initialized = true;
  UpdateCount();
}

void SymptomController::UpdateCount() {
  entryCount = 0;

  lfs_file_t file_p = {0};
  if (fs.FileOpen(&file_p, filename, LFS_O_RDONLY) != LFS_ERR_OK) {
    return;
  }

  uint8_t buffer[EntrySize];
  while (entryCount < MaxEntries) {
    int ret = fs.FileRead(&file_p, buffer, EntrySize);
    if (ret != static_cast<int>(EntrySize)) {
      break;
    }
    entryCount++;
  }

  fs.FileClose(&file_p);
}

bool SymptomController::AddEntry(uint32_t timestamp, SymptomType type, uint8_t severity, uint8_t frequency, uint8_t duration) {
  if (!IsValidType(type) || !IsValidRating(severity) || !IsValidRating(frequency) || !IsValidRating(duration)) {
    return false;
  }
  if (entryCount >= MaxEntries) {
    return false;
  }

  uint8_t buffer[EntrySize] = {0};
  buffer[0] = static_cast<uint8_t>(timestamp >> 0);
  buffer[1] = static_cast<uint8_t>(timestamp >> 8);
  buffer[2] = static_cast<uint8_t>(timestamp >> 16);
  buffer[3] = static_cast<uint8_t>(timestamp >> 24);
  buffer[4] = static_cast<uint8_t>(type);
  buffer[5] = severity;
  buffer[6] = frequency;
  buffer[7] = duration;
  // @8..@11 remain zero (reserved)

  lfs_file_t file_p = {0};
  if (fs.FileOpen(&file_p, filename, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_APPEND) != LFS_ERR_OK) {
    return false;
  }
  int ret = fs.FileWrite(&file_p, buffer, EntrySize);
  fs.FileClose(&file_p);

  if (ret != static_cast<int>(EntrySize)) {
    return false;
  }

  entryCount++;
  return true;
}

bool SymptomController::ReadEntry(uint16_t index, Entry& entry) {
  if (index >= entryCount) {
    return false;
  }

  lfs_file_t file_p = {0};
  if (fs.FileOpen(&file_p, filename, LFS_O_RDONLY) != LFS_ERR_OK) {
    return false;
  }

  uint8_t buffer[EntrySize] = {0};
  // lfs_file_seek returns the new position (>= 0) on success, negative on error
  int ret = fs.FileSeek(&file_p, static_cast<uint32_t>(index) * EntrySize);
  if (ret >= 0) {
    ret = fs.FileRead(&file_p, buffer, EntrySize);
  }
  fs.FileClose(&file_p);

  if (ret != static_cast<int>(EntrySize)) {
    return false;
  }

  entry.timestamp = static_cast<uint32_t>(buffer[0]) | (static_cast<uint32_t>(buffer[1]) << 8) |
                    (static_cast<uint32_t>(buffer[2]) << 16) | (static_cast<uint32_t>(buffer[3]) << 24);
  uint8_t type = buffer[4];
  entry.type = IsValidType(static_cast<SymptomType>(type)) ? static_cast<SymptomType>(type) : SymptomType::Tremor;
  entry.severity = buffer[5];
  entry.frequency = buffer[6];
  entry.duration = buffer[7];
  return true;
}

void SymptomController::ClearEntries() {
  fs.FileDelete(filename);
  entryCount = 0;
}

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
