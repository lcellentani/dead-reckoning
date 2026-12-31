#pragma once

#include <optional>

#include "client/player_settings.h"
#include "scene/scene_history.h"
#include "sim/game_state.h"
#include "sim/input.h"

namespace dr::app {

// What the main loop plays: a LocalGame or a RemoteGame. It does not notice which.
class Game {
public:
    Game() = default;
    virtual ~Game() = default;

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // Call 60 times a second, each time with the player's next input.
    virtual void tick(const sim::Input& input, const client::PlayerSettings& settings) = 0;

    // Changes how ships fly, for tuning.
    virtual void set_flight(const sim::Flight& flight) = 0;

    // The player's own ship, as this client last heard of it. Nothing while it is not in a game.
    [[nodiscard]] virtual std::optional<sim::Ship> own_ship() const = 0;

    // What to draw. Empty until the first tick.
    [[nodiscard]] virtual const scene::SceneHistory& scenes() const = 0;
};

}  // namespace dr::app
