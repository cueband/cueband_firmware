// Symptom Diary Synchronization Service

#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include "SymptomService.h"

#include <host/ble_gatt.h>

int SymptomCallback(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt, void* arg) {
  auto symptomService = static_cast<Pinetime::Controllers::SymptomService*>(arg);
  return symptomService->OnCommand(conn_handle, attr_handle, ctxt);
}

Pinetime::Controllers::SymptomService::SymptomService(Ble& bleController, SymptomController& symptomController)
  : bleController {bleController}, symptomController {symptomController} {

  characteristicDefinition[0] = {
    .uuid = (ble_uuid_t*)(&symptomStatusCharUuid),
    .access_cb = SymptomCallback,
    .arg = this,
    .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
    .val_handle = &statusHandle
  };
  characteristicDefinition[1] = {
    .uuid = (ble_uuid_t*)(&symptomDataCharUuid),
    .access_cb = SymptomCallback,
    .arg = this,
    .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
    .val_handle = &dataHandle
  };
  characteristicDefinition[2] = {0};

  serviceDefinition[0] = {
    .type = BLE_GATT_SVC_TYPE_PRIMARY,
    .uuid = (ble_uuid_t*)&symptomUuid,
    .characteristics = characteristicDefinition
  };
  serviceDefinition[1] = {0};

  ResetState();
}

void Pinetime::Controllers::SymptomService::Init() {
  int res = 0;
  res = ble_gatts_count_cfg(serviceDefinition);
  ASSERT(res == 0);

  res = ble_gatts_add_svcs(serviceDefinition);
  ASSERT(res == 0);
}

void Pinetime::Controllers::SymptomService::ResetState() {
  readIndex = 0;
}

void Pinetime::Controllers::SymptomService::Disconnect() {
  ResetState();
}

int Pinetime::Controllers::SymptomService::OnCommand(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt* ctxt) {
  bool trusted = true;
#ifdef CUEBAND_TRUSTED_SYMPTOM
  trusted = bleController.IsTrusted();
#endif

  if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) { // Reading

    if (attr_handle == statusHandle) { // STATUS
      uint8_t status[8];
      memset(status, 0, sizeof(status));

      // Reset read index so a new sync session starts from the first entry
      readIndex = 0;

      // @0 Protocol version
      status[0] = 0x01;

      // @1 Number of symptom types
      status[1] = static_cast<uint8_t>(SymptomController::SymptomType::Count);

      // @2 Entry count
      uint16_t entryCount = symptomController.GetEntryCount();
      status[2] = static_cast<uint8_t>(entryCount >> 0);
      status[3] = static_cast<uint8_t>(entryCount >> 8);

      // @4 Maximum entries
      uint16_t maxEntries = symptomController.GetMaxEntries();
      status[4] = static_cast<uint8_t>(maxEntries >> 0);
      status[5] = static_cast<uint8_t>(maxEntries >> 8);

      // @6 Status flags
      if (symptomController.IsInitialized()) {
        status[6] |= 0x01; // b0 = service initialized
      }
      if (bleController.IsTrusted()) {
        status[6] |= 0x04; // b2 = connection trusted
      }

      int res = os_mbuf_append(ctxt->om, &status, sizeof(status));
      return (res == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;

    } else if (attr_handle == dataHandle && trusted) { // DATA: Read next entry
      uint8_t entryData[SymptomController::EntrySize];
      memset(entryData, 0xFF, sizeof(entryData));

      SymptomController::Entry entry;
      if (symptomController.ReadEntry(static_cast<uint16_t>(readIndex), entry)) {
        // @0 Timestamp (seconds since Unix epoch, little-endian)
        entryData[0] = static_cast<uint8_t>(entry.timestamp >> 0);
        entryData[1] = static_cast<uint8_t>(entry.timestamp >> 8);
        entryData[2] = static_cast<uint8_t>(entry.timestamp >> 16);
        entryData[3] = static_cast<uint8_t>(entry.timestamp >> 24);

        // @4 Symptom type
        entryData[4] = static_cast<uint8_t>(entry.type);

        // @5 Severity, @6 Frequency, @7 Duration
        entryData[5] = entry.severity;
        entryData[6] = entry.frequency;
        entryData[7] = entry.duration;

        // @8..@11 reserved (zero)
        entryData[8] = 0;
        entryData[9] = 0;
        entryData[10] = 0;
        entryData[11] = 0;

        readIndex++;
      }
      // Otherwise the record stays 0xFF as an end-of-list marker.

      int res = os_mbuf_append(ctxt->om, &entryData, sizeof(entryData));
      return (res == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }

  } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR && trusted) { // Writing
    size_t notifSize = OS_MBUF_PKTLEN(ctxt->om);
    uint8_t data[notifSize];
    os_mbuf_copydata(ctxt->om, 0, notifSize, data);

    if (attr_handle == statusHandle && notifSize >= 1) {
      if (data[0] == 0x01) { // CLEAR: delete all entries after a successful sync
        symptomController.ClearEntries();
      }
      // Other status commands are unhandled.
    } else if (attr_handle == dataHandle && notifSize == SymptomController::EntrySize) {
      uint32_t timestamp = static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
                           (static_cast<uint32_t>(data[2]) << 16) | (static_cast<uint32_t>(data[3]) << 24);
      auto type = static_cast<SymptomController::SymptomType>(data[4]);

      symptomController.AddEntry(timestamp, type, data[5], data[6], data[7]);
    }
    // Other writes are unhandled.
  }

  return BLE_ATT_ERR_UNLIKELY;
}

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
