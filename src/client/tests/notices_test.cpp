#include "client/notices.h"

#include <doctest/doctest.h>

#include "sim/tick.h"

using namespace dr;

TEST_CASE("the player reads for a few seconds who left and who lost connection") {
    net::Snapshot before;
    before.state.ships[0].active = true;
    before.state.ships[1].active = true;
    before.state.ships[4].active = true;
    net::Snapshot after;
    after.state.ships[0].active = true;
    after.departures[1] = net::Departure::Left;
    after.departures[4] = net::Departure::LostConnection;

    std::vector<client::Notice> notices;
    client::update(notices, before, after);
    REQUIRE(notices.size() == 2);
    CHECK(notices[0].text == "Player 2 left");
    CHECK(notices[1].text == "Player 5 lost connection");

    for (int i = 0; i < 4 * sim::kTicksPerSecond; ++i) {
        client::update(notices, after, after);
    }
    CHECK(notices.size() == 2);
    for (int i = 0; i < 2 * sim::kTicksPerSecond; ++i) {
        client::update(notices, after, after);
    }
    CHECK(notices.empty());
}

TEST_CASE("who went before this player joined is no news") {
    net::Snapshot first;
    first.departures[1] = net::Departure::Left;
    std::vector<client::Notice> notices;
    client::update(notices, {}, first);
    client::update(notices, first, first);
    CHECK(notices.empty());
}
