#include "messages.h"

#include <doctest/doctest.h>

using namespace dr;

TEST_CASE("an input and a snapshot survive the trip") {
    const lab::Input input{.client_tick = 7, .direction = -1.0f};
    CHECK(lab::read_input(lab::write_input(input)) == input);

    const lab::Snapshot snapshot{.server_tick = 8, .last_used_input = 5, .dots = {.own = 1.5f, .remote = 2.5f}};
    CHECK(lab::read_snapshot(lab::write_snapshot(snapshot)) == snapshot);
}

TEST_CASE("a packet that is cut short is refused") {
    net::Packet input = lab::write_input({});
    input.pop_back();
    CHECK_FALSE(lab::read_input(input));

    net::Packet snapshot = lab::write_snapshot({});
    snapshot.pop_back();
    CHECK_FALSE(lab::read_snapshot(snapshot));
}
