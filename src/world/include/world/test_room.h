#pragma once

#include "world/level.h"

namespace dr::world {

// One cell, about 15 x 20 m, for judging whether movement and drawing are right. Not meant to look good.
//
// Every face has its own colour, so you can tell which way you are facing with no "up" to rely on. No two sides
// match and the ceiling slopes, so a mirrored axis is visible in a screenshot. The light is off-centre, so wrong
// normals show up as wrong shading.
Level make_test_room();

}  // namespace dr::world
