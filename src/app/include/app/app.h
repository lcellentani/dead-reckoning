#pragma once

// app: the programs, and nothing else. It starts the other modules and connects them.
//
// Owns: main(), and which modules run together in one process.
// Does not own: any game logic. If something here needs explaining, it belongs in another module.
//
// Start reading at local_game.h, then dead_reckoning.cpp.
