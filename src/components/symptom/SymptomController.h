#pragma once

#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include <cstddef>
#include <cstdint>

#include "components/fs/FS.h"

namespace Pinetime {
  namespace Controllers {

    // On-device storage for symptom diary entries.
    // Entries are appended to a littlefs file as fixed-size binary records.
    // Record layout (12 bytes, little-endian):
    //   @0  uint32  timestamp (seconds since Unix epoch)
    //   @4  uint8   symptom type (0..3)
    //   @5  uint8   severity (1..5)
    //   @6  uint8   frequency (1..5)
    //   @7  uint8   duration (1..5)
    //   @8  uint8   flags (reserved, 0)
    //   @9  uint8   reserved (0)
    //   @10 uint16  reserved (0)
    class SymptomController {
    public:
      enum class SymptomType : uint8_t { Tremor = 0, GaitFreezing = 1, Drooling = 2, Choking = 3, Count = 4 };

      static constexpr uint8_t MinRating = 1;
      static constexpr uint8_t MaxRating = 5;
      static constexpr uint16_t MaxEntries = 512;
      static constexpr size_t EntrySize = 12;

      struct Entry {
        uint32_t timestamp = 0;
        SymptomType type = SymptomType::Tremor;
        uint8_t severity = MinRating;
        uint8_t frequency = MinRating;
        uint8_t duration = MinRating;
      };

      explicit SymptomController(FS& fs);

      void Init();

      // Append a new entry. Ratings must be in [MinRating, MaxRating].
      // Returns false when the store is full or a rating is invalid.
      bool AddEntry(uint32_t timestamp, SymptomType type, uint8_t severity, uint8_t frequency, uint8_t duration);

      uint16_t GetEntryCount() const {
        return entryCount;
      }
      constexpr uint16_t GetMaxEntries() const {
        return MaxEntries;
      }
      bool IsInitialized() const {
        return initialized;
      }

      // Read the entry at index into entry. Returns false when index is out of range.
      bool ReadEntry(uint16_t index, Entry& entry);

      void ClearEntries();

      static bool IsValidType(SymptomType type) {
        return static_cast<uint8_t>(type) < static_cast<uint8_t>(SymptomType::Count);
      }
      static bool IsValidRating(uint8_t rating) {
        return rating >= MinRating && rating <= MaxRating;
      }

    private:
      static constexpr const char* filename = "SYMPTOMS.BIN";

      FS& fs;
      uint16_t entryCount = 0;
      bool initialized = false;

      void UpdateCount();
    };

  } // namespace Controllers
} // namespace Pinetime

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
