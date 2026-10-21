#pragma once
#include <Arduino.h>

// Integration-only settings. Original main and auxiliary presets are NOT changed.
// 0 = UNSET. Measure each origin separately before entering a nonzero duration.
namespace MainAuxSettings {
constexpr uint32_t TRANSFER_TOP_MS = 0;
constexpr uint32_t TRANSFER_SIDE_MS = 0;
constexpr uint32_t MAX_TRANSFER_MS = 5000; // Same bound as original SET_TRANSFER.
// -1 = UNSET; 0 LEFT / 1 RIGHT / 2 END. These are bench assignments, not policy.
constexpr int8_t LABEL_DESTINATION = -1;
constexpr int8_t PIN_DESTINATION = -1;
constexpr int8_t LENS_DESTINATION = -1;
static_assert(TRANSFER_TOP_MS <= MAX_TRANSFER_MS && TRANSFER_SIDE_MS <= MAX_TRANSFER_MS,
              "Transfer duration outside original main limit");
static_assert(LABEL_DESTINATION >= -1 && LABEL_DESTINATION <= 2 &&
              PIN_DESTINATION >= -1 && PIN_DESTINATION <= 2 &&
              LENS_DESTINATION >= -1 && LENS_DESTINATION <= 2, "Invalid destination");
}
