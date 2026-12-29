#pragma once

#include "lab.h"
#include "net/fake_link.h"

namespace dr::lab {

// The sliders, in the units people use for networks. Latency and jitter count each way, as in FakeLinkSettings.
struct LinkSliders {
    float latency_ms = 50.0f;
    float jitter_ms = 0.0f;
    float loss_percent = 0.0f;
};

[[nodiscard]] net::FakeLinkSettings to_link_settings(const LinkSliders& sliders);

// Both draw with Dear ImGui, between its NewFrame() and Render().

// Returns the sliders as the player left them.
[[nodiscard]] LinkSliders draw_sliders(LinkSliders sliders);
// Direction is the key held right now, before any lag, to compare the dots with.
void draw_dots(const Picture& picture, float direction);

}  // namespace dr::lab
