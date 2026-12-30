#include "reconcile.h"

namespace dr::lab {

float reconcile(const Snapshot& snapshot, std::span<const Input> sent_inputs) {
    float predicted_own = snapshot.dots.own;
    for (const Input& input : sent_inputs) {
        // The snapshot's position already includes the older ones. Replaying those would count them twice.
        if (input.client_tick > snapshot.last_used_input) {
            predicted_own = move_dot(predicted_own, input.direction);
        }
    }

    return predicted_own;
}

}  // namespace dr::lab
