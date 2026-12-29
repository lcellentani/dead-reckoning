#pragma once

#include <cstdint>

namespace dr::lab {

// The key that the remote player holds, as in move_dot(). It stands in for a second person, who runs from side to side
// and rests at each end. The server asks for it, because the client knows nothing of what others press.
[[nodiscard]] float remote_direction(std::uint32_t server_tick);

}  // namespace dr::lab
