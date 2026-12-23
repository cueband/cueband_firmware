#ifdef CUEBAND_SIM_BUILD

// Minimal configuration for the InfiniSim simulator build.
// Disables hardware/BLE-heavy services so the UI and storage can be tested
// on a PC. Restore the original local configuration below for hardware builds.

#ifdef CUEBAND_HR_LOGGER
  #undef CUEBAND_HR_LOGGER
#endif
#ifdef CUEBAND_INFO_APP_ENABLED
  #undef CUEBAND_INFO_APP_ENABLED
#endif
#ifdef CUEBAND_ACTIVITY_ENABLED
  #undef CUEBAND_ACTIVITY_ENABLED
#endif
#ifdef CUEBAND_SERVICE_UART_ENABLED
  #undef CUEBAND_SERVICE_UART_ENABLED
#endif
#ifdef CUEBAND_STREAM_ENABLED
  #undef CUEBAND_STREAM_ENABLED
#endif
#ifdef CUEBAND_METRONOME_ENABLED
  #undef CUEBAND_METRONOME_ENABLED
#endif
#ifdef CUEBAND_DISABLE_APP_LAUNCHER
  #undef CUEBAND_DISABLE_APP_LAUNCHER
#endif
#ifdef CUEBAND_DISABLE_NOTIFICATIONS
  #undef CUEBAND_DISABLE_NOTIFICATIONS
#endif
#ifdef CUEBAND_LONGER_PRESS_INFO
  #undef CUEBAND_LONGER_PRESS_INFO
#endif

#else

#include "cueband.local.example.h"

// Test build: entirely disable app launcher and notifications
#define CUEBAND_DISABLE_APP_LAUNCHER
#define CUEBAND_DISABLE_NOTIFICATIONS

#endif
