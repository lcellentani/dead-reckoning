#pragma once

// world: the level that ships fly through.
//
// Owns: level geometry. From M1 also portals and collision queries.
// Does not own: ships, players, or anything else that changes while playing. A Level is constant once built.
//
// Coordinates, for the whole project: right-handed, +X right, +Y up, -Z forward. Metres, seconds, radians.
//
// Start reading at level.h, then test_room.h.
