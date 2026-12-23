#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include "SymptomTracker.h"

#include <chrono>

using namespace Pinetime::Applications::Screens;
using SymptomController = Pinetime::Controllers::SymptomController;
using SymptomType = SymptomController::SymptomType;

namespace {
  void eventHandler(lv_obj_t* obj, lv_event_t event) {
    auto* screen = static_cast<SymptomTracker*>(obj->user_data);
    screen->OnEvent(obj, event);
  }

  const char* shortLabels[4] = {"Tremor", "Gait freezing", "Drooling", "Choking"};
  const char* fullLabels[4] = {"Tremor management", "Gait freezing (FOG)", "Drooling (Sialorrhea)", "Choking support"};

  struct QuestionDef {
    const char* title;
    const char* options[5];
  };

  // One definition per question page, in Page::Severity..Page::Duration order.
  // Option texts and endpoint meanings match the CueBand web app diary.
  const QuestionDef questions[3] = {
    {"Severity", {"1  Mild", "2", "3", "4", "5  Severe"}},
    {"Frequency", {"1  Occasional", "2", "3", "4", "5  Constant"}},
    {"Duration", {"1  Very short", "2", "3", "4", "5  Extended"}},
  };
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

lv_obj_t* SymptomTracker::CreateButton(const char* text, int16_t x, int16_t y, int16_t w, int16_t h) {
  lv_obj_t* button = lv_btn_create(lv_scr_act(), nullptr);
  button->user_data = this;
  lv_obj_set_event_cb(button, eventHandler);
  lv_obj_set_pos(button, x, y);
  lv_obj_set_size(button, w, h);
  lv_obj_set_style_local_bg_color(button, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_AQUA);
  lv_obj_set_style_local_bg_opa(button, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, LV_OPA_50);

  lv_obj_t* label = lv_label_create(button, nullptr);
  lv_label_set_text(label, text);
  lv_obj_align(label, nullptr, LV_ALIGN_CENTER, 0, 0);
  return button;
}

void SymptomTracker::ResetObjects() {
  // Drop all object pointers after lv_obj_clean() so stale pointers can never
  // alias newly created objects (LVGL may reuse freed memory).
  statusLabel = nullptr;
  for (auto& button : symptomButtons) {
    button = nullptr;
  }
  for (auto& button : optionButtons) {
    button = nullptr;
  }
  backButton = nullptr;
  nextButton = nullptr;
  saveButton = nullptr;
}

void SymptomTracker::ShowListPage(const char* status) {
  page = Page::List;
  lv_obj_clean(lv_scr_act());
  ResetObjects();

  lv_obj_t* title = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(title, "Symptom Diary");
  lv_obj_align(title, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 2);

  statusLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(statusLabel, status == nullptr ? "" : status);
  lv_obj_align(statusLabel, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 28);

  for (int i = 0; i < 4; i++) {
    symptomButtons[i] = CreateButton(shortLabels[i], 10, 50 + i * 45, 220, 40);
  }
}

void SymptomTracker::ShowQuestionPage(Page newPage) {
  page = newPage;
  lv_obj_clean(lv_scr_act());
  ResetObjects();

  const QuestionDef& q = questions[static_cast<int>(page) - static_cast<int>(Page::Severity)];

  lv_obj_t* title = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(title, q.title);
  lv_obj_align(title, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 4);

  // The option buttons carry the endpoint meanings (e.g. "1  Mild" / "5  Severe"),
  // so no separate scale hint line is needed (it would not fit the display width).
  for (int i = 0; i < 5; i++) {
    optionButtons[i] = CreateButton(q.options[i], 20, 44 + i * 30, 200, 28);
  }
  UpdateOptionSelection();

  backButton = CreateButton("< Back", 10, 204, 105, 32);
  nextButton = CreateButton("Next >", 125, 204, 105, 32);
}

void SymptomTracker::ShowSummaryPage() {
  page = Page::Summary;
  lv_obj_clean(lv_scr_act());
  ResetObjects();

  lv_obj_t* title = lv_label_create(lv_scr_act(), nullptr);
  lv_label_set_text(title, fullLabels[static_cast<uint8_t>(selectedType)]);
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(title, 236);
  lv_obj_align(title, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 4);

  const char* scaleLabels[3] = {"Severity", "Frequency", "Duration"};
  const uint8_t values[3] = {severity, frequency, duration};
  for (int i = 0; i < 3; i++) {
    lv_obj_t* row = lv_label_create(lv_scr_act(), nullptr);
    lv_label_set_text_fmt(row, "%s:  %d", scaleLabels[i], values[i]);
    lv_obj_align(row, lv_scr_act(), LV_ALIGN_IN_TOP_LEFT, 24, 60 + i * 40);
  }

  backButton = CreateButton("< Back", 10, 204, 105, 32);
  saveButton = CreateButton("Save", 125, 204, 105, 32);
}

void SymptomTracker::UpdateOptionSelection() {
  const uint8_t current = CurrentValue();
  for (int i = 0; i < 5; i++) {
    if (optionButtons[i] == nullptr) {
      continue;
    }
    lv_obj_set_style_local_bg_opa(optionButtons[i],
                                  LV_BTN_PART_MAIN,
                                  LV_STATE_DEFAULT,
                                  (i + 1 == current) ? LV_OPA_COVER : LV_OPA_50);
  }
}

uint8_t& SymptomTracker::CurrentValue() {
  switch (page) {
    case Page::Frequency:
      return frequency;
    case Page::Duration:
      return duration;
    case Page::Severity:
    default:
      return severity;
  }
}

void SymptomTracker::GoNext() {
  switch (page) {
    case Page::Severity:
      ShowQuestionPage(Page::Frequency);
      break;
    case Page::Frequency:
      ShowQuestionPage(Page::Duration);
      break;
    case Page::Duration:
      ShowSummaryPage();
      break;
    default:
      break;
  }
}

void SymptomTracker::GoBack() {
  switch (page) {
    case Page::Severity:
      ShowListPage();
      break;
    case Page::Frequency:
      ShowQuestionPage(Page::Severity);
      break;
    case Page::Duration:
      ShowQuestionPage(Page::Frequency);
      break;
    case Page::Summary:
      ShowQuestionPage(Page::Duration);
      break;
    default:
      running = false;
      break;
  }
}

void SymptomTracker::SaveEntry() {
  auto now = dateTimeController.CurrentDateTime();
  uint32_t timestamp = static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count());

  if (symptomController.AddEntry(timestamp, selectedType, severity, frequency, duration)) {
    ShowListPage("Entry saved");
  } else {
    ShowListPage("Storage full");
  }
}

void SymptomTracker::OnEvent(lv_obj_t* obj, lv_event_t event) {
  if (event != LV_EVENT_CLICKED) {
    return;
  }

  if (page == Page::List) {
    for (int i = 0; i < 4; i++) {
      if (obj == symptomButtons[i]) {
        selectedType = static_cast<SymptomType>(i);
        severity = 3;
        frequency = 3;
        duration = 3;
        ShowQuestionPage(Page::Severity);
        return;
      }
    }
    return;
  }

  if (page == Page::Severity || page == Page::Frequency || page == Page::Duration) {
    for (int i = 0; i < 5; i++) {
      if (obj == optionButtons[i]) {
        CurrentValue() = static_cast<uint8_t>(i + 1);
        UpdateOptionSelection();
        return;
      }
    }
    if (obj == backButton) {
      GoBack();
    } else if (obj == nextButton) {
      GoNext();
    }
    return;
  }

  if (page == Page::Summary) {
    if (obj == backButton) {
      GoBack();
    } else if (obj == saveButton) {
      SaveEntry();
    }
  }
}

bool SymptomTracker::OnTouchEvent(TouchEvents event) {
  if (event == TouchEvents::SwipeDown) {
    GoBack();
    return true;
  }
  return false;
}

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
