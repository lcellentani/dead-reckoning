#include "draw_lab.h"

#include <imgui.h>

namespace dr::lab {

namespace {

constexpr ImU32 kTrackColor = IM_COL32(90, 96, 110, 255);
constexpr ImU32 kTextColor = IM_COL32(225, 228, 235, 255);
constexpr ImU32 kServerColor = IM_COL32(255, 190, 70, 255);
constexpr ImU32 kClientColor = IM_COL32(90, 190, 255, 255);

constexpr float kMargin = 60.0f;  // pixels, left and right of the line
constexpr float kDotRadius = 12.0f;
// Wider than the dot, so that a dot in the right place sits inside its ring and both stay visible.
constexpr float kRingRadius = 19.0f;

const char* name_of_key(float direction) {
    if (direction == 0.0f) {
        return "no key held";
    }
    return direction > 0.0f ? "RIGHT held" : "LEFT held";
}

void draw_track(ImDrawList& list, float y, float server_position, float client_position) {
    const float width = ImGui::GetIO().DisplaySize.x - 2.0f * kMargin;
    const auto to_x = [width](float position) { return kMargin + width * position / kLineLength; };

    list.AddLine({to_x(0.0f), y}, {to_x(kLineLength), y}, kTrackColor, 2.0f);
    list.AddCircleFilled({to_x(client_position), y}, kDotRadius, kClientColor);
    list.AddCircle({to_x(server_position), y}, kRingRadius, kServerColor, 0, 3.0f);
}

}  // namespace

net::FakeLinkSettings to_link_settings(const LinkSliders& sliders) {
    return {.latency_seconds = sliders.latency_ms / 1000.0,
            .jitter_seconds = sliders.jitter_ms / 1000.0,
            .loss = sliders.loss_percent / 100.0};
}

Controls draw_controls(Controls controls) {
    ImGui::SetNextWindowPos({0.0f, 0.0f});
    ImGui::SetNextWindowSize({ImGui::GetIO().DisplaySize.x, 0.0f});
    ImGui::Begin("Controls", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    ImGui::PushItemWidth(0.5f * ImGui::GetIO().DisplaySize.x);
    // AlwaysClamp also limits numbers typed in after Ctrl+click.
    constexpr ImGuiSliderFlags kFlags = ImGuiSliderFlags_AlwaysClamp;
    ImGui::SliderFloat("Latency, each way", &controls.link.latency_ms, 0.0f, 300.0f, "%.0f ms", kFlags);
    ImGui::SliderFloat("Jitter: up to this much later", &controls.link.jitter_ms, 0.0f, 200.0f, "%.0f ms", kFlags);
    ImGui::SliderFloat("Packets lost", &controls.link.loss_percent, 0.0f, 50.0f, "%.0f %%", kFlags);
    ImGui::PopItemWidth();
    ImGui::Checkbox("Prediction: move your dot without waiting for the server", &controls.techniques.prediction);
    ImGui::BeginDisabled(!controls.techniques.prediction);
    ImGui::Checkbox("Reconciliation: correct your dot whenever the server answers",
                    &controls.techniques.reconciliation);
    ImGui::EndDisabled();
    ImGui::Checkbox("Interpolation: glide the remote dot from snapshot to snapshot",
                    &controls.techniques.interpolation);
    ImGui::Text("Hold the left or right arrow key, or A and D, to move your dot. Esc quits.");
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kClientColor), "Dot: where your client draws it");
    ImGui::SameLine(0.0f, 40.0f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kServerColor), "Ring: where the server has it right now");
    ImGui::End();
    return controls;
}

void draw_dots(const Picture& picture, float direction) {
    ImDrawList& list = *ImGui::GetBackgroundDrawList();
    const float height = ImGui::GetIO().DisplaySize.y;
    const float own_y = 0.55f * height;
    const float remote_y = 0.8f * height;
    constexpr float kLabelAbove = 60.0f;  // pixels between a line and its label

    list.AddText({kMargin, own_y - kLabelAbove}, kTextColor, "You:");
    list.AddText({kMargin + 45.0f, own_y - kLabelAbove}, kTextColor, name_of_key(direction));
    draw_track(list, own_y, picture.server.own, picture.client.own);

    list.AddText({kMargin, remote_y - kLabelAbove}, kTextColor, "Remote player");
    draw_track(list, remote_y, picture.server.remote, picture.client.remote);
}

}  // namespace dr::lab
