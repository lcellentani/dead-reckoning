#pragma once

// render: draws the level and a Scene.
//
// Owns: every GPU resource, the shaders, and screenshots.
// Does not own: the window (`client` does), or any knowledge of the game, the network or time.
//
// There is one pass: every surface goes through the same shader, with a depth buffer to sort out what is in front.
//
// Start reading at renderer.h, then Renderer::draw_surfaces() in renderer.cpp, then shaders/surface.hlsl.
