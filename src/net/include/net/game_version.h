#pragma once

#include <cstdint>

namespace dr::net {

// Stands for the source code of `world`, `sim`, `net` and `server` that this program was built from. Two programs with
// the same number agree on the rules, the level and what every byte of a packet means. `client` is not part of it,
// because a server cannot tell how a client is made.
//
// Worked out by cmake/game_version.cmake, so nobody has to remember to raise it.
std::uint32_t game_version();

}  // namespace dr::net
