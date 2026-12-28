#pragma once

#include "client/flight_meter.h"
#include "client/player_settings.h"
#include "scene/scene.h"
#include "sim/game_state.h"
#include "world/level.h"

namespace dr::client {

// What is drawn over the picture for the player who flies `ship`.
scene::Hud write_hud(const sim::Ship& ship, const sim::Flight& flight, const FlightMeter& meter,
                     const PlayerSettings& settings, const world::Level& level);

}  // namespace dr::client
