#pragma once

#include "sim/input.h"

namespace dr::client {

// The input for one tick of a fixed flight: forward while turning left and rolling, then straight on.
// The same every run, so two screenshots of it can be compared.
sim::Input scripted_input(int tick);

}  // namespace dr::client
