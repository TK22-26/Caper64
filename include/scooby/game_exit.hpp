#pragma once

namespace scooby {
// Sent by the game process to CaperService before any gameplay starts.
// Keep the driver-specific diagnostic in the private game log.
inline constexpr int graphics_startup_failed=78;
}
