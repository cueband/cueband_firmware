// Symptom Diary Synchronization Service
// Provides BLE access to symptom diary entries stored on the device.

#pragma once

#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include <cstdint>
#define min // workaround: nimble's min/max macros conflict with libstdc++
#define max
#include <host/ble_gap.h>
#include <host/ble_uuid.h>
#undef max
#undef min

#include "components/ble/BleController.h"
#include "components/symptom/SymptomController.h"

// faa21000-3a02-417d-90a7-23f4a9c6745f
#define SYMPTOM_SERVICE_UUID_BASE {0x5f, 0x74, 0xc6, 0xa9, 0xf4, 0x23, 0xa7, 0x90, 0x7d, 0x41, 0x02, 0x3a, 0x00, 0x10, 0xa2, 0xfa}

// faa21001-3a02-417d-90a7-23f4a9c6745f
#define SYMPTOM_SERVICE_UUID_STATUS {0x5f, 0x74, 0xc6, 0xa9, 0xf4, 0x23, 0xa7, 0x90, 0x7d, 0x41, 0x02, 0x3a, 0x01, 0x10, 0xa2, 0xfa}

// faa21002-3a02-417d-90a7-23f4a9c6745f
#define SYMPTOM_SERVICE_UUID_DATA {0x5f, 0x74, 0xc6, 0xa9, 0xf4, 0x23, 0xa7, 0x90, 0x7d, 0x41, 0x02, 0x3a, 0x02, 0x10, 0xa2, 0xfa}

namespace Pinetime {
  namespace Controllers {

    // BLE GATT service for syncing symptom diary entries.
    //
    // Sync workflow: read Status, read Data until the 0xFF end marker,
    // then write 0x01 to Status to clear the synced entries. Write access
    // requires a trusted connection when CUEBAND_TRUSTED_SYMPTOM is enabled.
    //
    // Status characteristic (read/write):
    //   Read:
    //     @0  uint8   protocol version (1)
    //     @1  uint8   number of symptom types (4)
    //     @2  uint16  entry count (little-endian)
    //     @4  uint16  maximum entries (little-endian)
    //     @6  uint8   flags: b0 = service initialized, b2 = connection trusted
    //     @7  uint8   reserved
    //     Reading status also resets the data read index.
    //   Write:
    //     @0  uint8   command: 0x01 = clear all entries (send after a
    //         successful sync so the store does not fill up). Other values
    //         are ignored. The cleared state is confirmed by reading status
    //         again (entry count = 0).
    //
    // Data characteristic (read/write):
    //   Read:  returns the next entry as a 12-byte record (same layout as
    //          SymptomController), advancing an internal index. After the
    //          last entry, returns 12 bytes of 0xFF as an end marker.
    //   Write: accepts a single 12-byte entry record and appends it to the
    //          on-device store.
    class SymptomService {
    public:
      explicit SymptomService(Ble& bleController, SymptomController& symptomController);

      void Init();
      void Disconnect();

      int OnCommand(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt);

    private:
      void ResetState();

      ble_uuid128_t symptomUuid {.u = {.type = BLE_UUID_TYPE_128}, .value = SYMPTOM_SERVICE_UUID_BASE};

      ble_uuid128_t symptomStatusCharUuid {.u = {.type = BLE_UUID_TYPE_128}, .value = SYMPTOM_SERVICE_UUID_STATUS};
      ble_uuid128_t symptomDataCharUuid {.u = {.type = BLE_UUID_TYPE_128}, .value = SYMPTOM_SERVICE_UUID_DATA};

      struct ble_gatt_chr_def characteristicDefinition[3];
      struct ble_gatt_svc_def serviceDefinition[2];

      Ble& bleController;
      SymptomController& symptomController;

      uint16_t statusHandle;
      uint16_t dataHandle;

      size_t readIndex = 0;
    };

  } // namespace Controllers
} // namespace Pinetime

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
