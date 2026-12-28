#pragma once

// render: draws the level and a Scene.
//
// Owns: every GPU resource, the shaders, and screenshots.
// Does not own: the window (`client` does), or any knowledge of the game, the network or time.
//
// There are two passes. The first draws every surface with the same shader, and a depth buffer sorts out what is in
// front. The second draws the Hud flat over it, with Dear ImGui.
//
// Start reading at renderer.h, then Renderer::draw_scene() in renderer.cpp, then shaders/surface.hlsl.
