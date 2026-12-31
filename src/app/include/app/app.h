#pragma once

// app: the programs, and nothing else. It starts the other modules and connects them.
//
// Owns: main(), and which modules run together in one process.
// Does not own: any game logic. If something here needs explaining, it belongs in another module.
//
// Start reading at dead_reckoning.cpp, which plays a local_game.h or a remote_game.h. dedicated_server.cpp is the other
// program.
