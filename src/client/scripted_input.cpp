#include "client/scripted_input.h"

namespace dr::client {

sim::Input scripted_input(int tick) {
    constexpr int kTurnTicks = 40;
    if (tick < kTurnTicks) {
        return {.move = {0.0f, 0.0f, -0.5f}, .turn = {0.05f, 0.3f, 0.15f}};
    }
    return {.move = {0.0f, 0.0f, -0.5f}};
}

}  // namespace dr::client
