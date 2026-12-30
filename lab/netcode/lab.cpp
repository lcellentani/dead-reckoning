#include "lab.h"

#include "sim/tick.h"

namespace dr::lab {

Picture blend(const Picture& previous, const Picture& latest, float fraction) {
    return {.server = blend(previous.server, latest.server, fraction),
            .client = blend(previous.client, latest.client, fraction)};
}

Lab::Lab(const net::FakeLinkSettings& link_settings) : link_(link_settings) {}

void Lab::tick(float direction, const Techniques& techniques) {
    link_.advance(sim::kTickSeconds);

    // The same order as in the game: without latency, a key reaches the server and the answer is back in one tick.
    send_input(client_, direction, link_.client_end());
    predict(client_, direction, techniques);
    lab::tick(server_, link_.server_end());
    receive_snapshots(client_, link_.client_end(), techniques);
    advance_shown_tick(client_);

    previous_ = latest_;
    latest_ = {.server = server_.dots, .client = place_dots(client_, techniques)};
}

}  // namespace dr::lab
