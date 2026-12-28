#pragma once

// client: one player's side of the game.
//
// Owns: the window, the input devices, the player's settings, what this player knows about the game, and turning that
// into a Scene and its Hud.
// From M2 also prediction and interpolation.
// Does not own: the real game state (`server` has it), or drawing (`render` does it).
//
// Only window.h and device_input.h need a screen. The rest also builds on Linux, so it can be tested there.
//
// Start reading at controls.h, then session.h, then write_scene.h and write_hud.h.
