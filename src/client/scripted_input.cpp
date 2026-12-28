#include "client/scripted_input.h"

namespace dr::client {

sim::Input scripted_input(int tick) {
    constexpr int kTurnTicks = 40;
    if (tick < kTurnTicks) {
        return {.move = {0.0f, 0.0f, -0.5f}, .turn = {0.12f, 0.75f, 0.4f}};
    }
    return {.move = {0.0f, 0.0f, -0.5f}};
}

}  // namespace dr::client
