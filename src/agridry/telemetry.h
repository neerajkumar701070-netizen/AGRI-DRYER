#pragma once

#include "controller.h"
#include <cstddef>

namespace agridry {

// Writes one JSON object, without a trailing newline. No dynamic allocation.
// False means the buffer was too small; no partial JSON is returned.
bool formatTelemetry(char* buffer, std::size_t capacity, const Controller& controller,
                     std::uint32_t nowMs, bool simulated, bool outputsEnabled);

} // namespace agridry
