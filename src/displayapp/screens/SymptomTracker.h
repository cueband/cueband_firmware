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
      // Page 1: pick a symptom from the option list.
      // Page 2: rate the symptom on severity, frequency and duration
      //         (each a 5-point scale) and save the entry locally.
      class SymptomTracker : public Screen {
      public:
        SymptomTracker(DisplayApp* app,
                       Controllers::SymptomController& symptomController,
                       Controllers::DateTime& dateTimeController);
        ~SymptomTracker() override;

        void OnEvent(lv_obj_t* obj, lv_event_t event);
        bool OnTouchEvent(TouchEvents event) override;

      private:
        void ShowListPage(const char* status = nullptr);
        void ShowRatingPage(Controllers::SymptomController::SymptomType type);

        Controllers::SymptomController& symptomController;
        Controllers::DateTime& dateTimeController;

        Controllers::SymptomController::SymptomType selectedType = Controllers::SymptomController::SymptomType::Tremor;
        bool ratingPage = false;

        lv_obj_t* statusLabel = nullptr;
        lv_obj_t* symptomButtons[4] = {nullptr, nullptr, nullptr, nullptr};
        lv_obj_t* severityDropdown = nullptr;
        lv_obj_t* frequencyDropdown = nullptr;
        lv_obj_t* durationDropdown = nullptr;
        lv_obj_t* saveButton = nullptr;
      };

    } // namespace Screens
  }   // namespace Applications
} // namespace Pinetime

#endif // CUEBAND_SYMPTOM_TRACKER_ENABLED
