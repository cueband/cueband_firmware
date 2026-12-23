#pragma once

#include "cueband.h"

#ifdef CUEBAND_SYMPTOM_TRACKER_ENABLED

#include <cstdint>
#include <lvgl/lvgl.h>

#include "displayapp/screens/Screen.h"
#include "components/datetime/DateTimeController.h"
#include "components/symptom/SymptomController.h"

namespace Pinetime {
  namespace Applications {
    namespace Screens {

      // Symptom diary entry screen.
      // Walks the user through one question per screen so each page can use
      // the full display:
      //   pick a symptom -> severity -> frequency -> duration -> summary -> save.
      // Question pages show the five scale values as large buttons with
      // Back/Next navigation; the summary page is read-only with a final Save.
      class SymptomTracker : public Screen {
      public:
        SymptomTracker(DisplayApp* app,
                       Controllers::SymptomController& symptomController,
                       Controllers::DateTime& dateTimeController);
        ~SymptomTracker() override;

        void OnEvent(lv_obj_t* obj, lv_event_t event);
        bool OnTouchEvent(TouchEvents event) override;

      private:
        enum class Page { List, Severity, Frequency, Duration, Summary };

        void ShowListPage(const char* status = nullptr);
        void ShowQuestionPage(Page page);
        void ShowSummaryPage();
        void ResetObjects();
        void UpdateOptionSelection();
        void GoNext();
        void GoBack();
        void SaveEntry();

        uint8_t& CurrentValue();
        lv_obj_t* CreateButton(const char* text, int16_t x, int16_t y, int16_t w, int16_t h);

        Controllers::SymptomController& symptomController;
        Controllers::DateTime& dateTimeController;

        Page page = Page::List;
        Controllers::SymptomController::SymptomType selectedType = Controllers::SymptomController::SymptomType::Tremor;
        uint8_t severity = 3;
        uint8_t frequency = 3;
        uint8_t duration = 3;

        lv_obj_t* statusLabel = nullptr;
        lv_obj_t* symptomButtons[4] = {nullptr, nullptr, nullptr, nullptr};
        lv_obj_t* optionButtons[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
        lv_obj_t* backButton = nullptr;
        lv_obj_t* nextButton = nullptr;
        lv_obj_t* saveButton = nullptr;
      };

    } // namespace Screens
  }   // namespace Applications
} // namespace Pinetime

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
