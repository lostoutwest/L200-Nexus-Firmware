#pragma once

// Selected hardware: L200 NodeMCU-32S. Do not reuse the other project firmware.
#if defined(ARDUINO_ARCH_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32)
#error "L200 NodeMCU-32S: incorrect chip target selected"
#endif
