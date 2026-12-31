#pragma once

// sim: the rules of the game, as one function: step(state, inputs) -> state.
//
// Owns: the game state and how it changes in one tick.
// Does not own: time (it is told when to step, and never reads a clock), the network, drawing, input devices.
// Server and client both run this code, so anything it reads must be in GameState, in the inputs or in the level.
//
// Start reading at game_state.h, then input.h, then step.cpp. It calls flight.cpp, wall_hit.cpp and
// bump.cpp, in that order.
