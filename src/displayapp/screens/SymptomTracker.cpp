#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include "SymptomTracker.h"

#include <chrono>

using namespace Pinetime::Applications::Screens;
using SymptomType = Pinetime::Controllers::SymptomController::SymptomType;

namespace {
  void eventHandler(lv_obj_t* obj, lv_event_t event) {
    auto* screen = static_cast<SymptomTracker*>(obj->user_data);
    screen->OnEvent(obj, event);
  }

  const char* shortLabels[4] = {"Tremor", "Gait freezing", "Drooling", "Choking"};
  const char* fullLabels[4] = {"Tremor management", "Gait freezing (FOG)", "Drooling (Sialorrhea)", "Choking support"};
  const char* scaleLabels[3] = {"Severity", "Frequency", "Duration"};
}

SymptomTracker::SymptomTracker(DisplayApp* app,
                               Controllers::SymptomController& symptomController,
                               Controllers::DateTime& dateTimeController)
  : Screen(app), symptomController {symptomController}, dateTimeController {dateTimeController} {
  ShowListPage();
}

SymptomTracker::~SymptomTracker() {
  lv_obj_clean(lv_scr_act());
}

void SymptomTracker::ShowListPage(const char* status) {
  ratingPage = false;
  lv_obj_clean(lv_scr_act());

  lv_obj_t* title = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(title, "Symptom Diary");
  lv_obj_align(title, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 2);

  statusLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(statusLabel, status == nullptr ? "" : status);
  lv_obj_align(statusLabel, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 28);

  for (int i = 0; i < 4; i++) {
    lv_obj_t* button = lv_btn_create(lv_scr_act(), nullptr);
    button->user_data = this;
    lv_obj_set_event_cb(button, eventHandler);
    lv_obj_set_size(button, 220, 40);
    lv_obj_align(button, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 50 + i * 45);
    lv_obj_set_style_local_bg_opa(button, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_OPA_50);

    lv_obj_t* label = lv_label_create(button, nullptr);
    lv_label_set_text(label, shortLabels[i]);
    lv_obj_align(label, nullptr, LV_ALIGN_CENTER, 0, 0);

    symptomButtons[i] = button;
  }
}

void SymptomTracker::ShowRatingPage(SymptomType type) {
  ratingPage = true;
  lv_obj_clean(lv_scr_act());

  lv_obj_t* title = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(title, fullLabels[static_cast<uint8_t>(type)]);
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(title, 236);
  lv_obj_align(title, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 2);

  lv_obj_t** dropdowns[3] = {&severityDropdown, &frequencyDropdown, &durationDropdown};
  for (int i = 0; i < 3; i++) {
    int y = 40 + i * 55;

    lv_obj_t* label = lv_label_create(lv_scr_act(), nullptr);
    lv_label_set_text(label, scaleLabels[i]);
    lv_obj_align(label, lv_scr_act(), LV_ALIGN_IN_TOP_LEFT, 8, y + 12);

    lv_obj_t* dropdown = lv_dropdown_create(lv_scr_act(), nullptr);
    dropdown->user_data = this;
    lv_obj_set_event_cb(dropdown, eventHandler);
    lv_obj_set_size(dropdown, 110, 40);
    lv_obj_align(dropdown, lv_scr_act(), LV_ALIGN_IN_TOP_RIGHT, -8, y);
    lv_dropdown_set_options(dropdown, "1\n2\n3\n4\n5");
    lv_dropdown_set_selected(dropdown, 2);

    *dropdowns[i] = dropdown;
  }

  saveButton = lv_btn_create(lv_scr_act(), nullptr);
  saveButton->user_data = this;
  lv_obj_set_event_cb(saveButton, eventHandler);
  lv_obj_set_size(saveButton, 220, 40);
  lv_obj_align(saveButton, lv_scr_act(), LV_ALIGN_IN_BOTTOM_MID, 0, -2);
  lv_obj_set_style_local_bg_opa(saveButton, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_OPA_50);

  lv_obj_t* saveLabel = lv_label_create(saveButton, nullptr);
  lv_label_set_text(saveLabel, "Save");
  lv_obj_align(saveLabel, nullptr, LV_ALIGN_CENTER, 0, 0);
}

void SymptomTracker::OnEvent(lv_obj_t* obj, lv_event_t event) {
  if (event != LV_EVENT_CLICKED) {
    return;
  }

  if (!ratingPage) {
    for (int i = 0; i < 4; i++) {
      if (obj == symptomButtons[i]) {
        selectedType = static_cast<SymptomType>(i);
        ShowRatingPage(selectedType);
        return;
      }
    }
  } else if (obj == saveButton) {
    uint8_t severity = static_cast<uint8_t>(lv_dropdown_get_selected(severityDropdown) + 1);
    uint8_t frequency = static_cast<uint8_t>(lv_dropdown_get_selected(frequencyDropdown) + 1);
    uint8_t duration = static_cast<uint8_t>(lv_dropdown_get_selected(durationDropdown) + 1);

    auto now = dateTimeController.CurrentDateTime();
    uint32_t timestamp = static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count());

    if (symptomController.AddEntry(timestamp, selectedType, severity, frequency, duration)) {
      ShowListPage("Entry saved");
    } else {
      ShowListPage("Storage full");
    }
  }
}

bool SymptomTracker::OnTouchEvent(TouchEvents event) {
  if (event == TouchEvents::SwipeDown) {
    if (ratingPage) {
      ShowListPage();
    } else {
      running = false;
    }
    return true;
  }
  return false;
}

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
