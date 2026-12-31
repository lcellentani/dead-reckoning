#pragma once

#include <optional>
#include <string>
#include <vector>

#include "net/messages.h"

namespace dr::client {

// A short line about another player, such as "Player 2 left", which stays on the screen for a few seconds.
struct Notice {
    std::string text;
    int ticks_left = 0;
};

// Call once per tick, with the newest snapshot before and after receiving. Adds a line for every player who has gone in
// between, and takes away the lines that have been up long enough.
void update(std::vector<Notice>& notices, const std::optional<net::Snapshot>& before,
            const std::optional<net::Snapshot>& after);

}  // namespace dr::client
