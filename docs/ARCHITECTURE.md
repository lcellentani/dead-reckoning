# Architecture

Reading this page should take five minutes. If it grows past that, cut it.

## The idea in one paragraph

The game is a function: `step(state, inputs) -> state`, run 60 times a second. The server runs it and is always right. Each client runs the same function early for its own ship, so controls feel instant, and corrects itself when the server disagrees. Everything else is either getting inputs in or getting pixels out. Single-player is a server and a client in one process, so there is only one code path.

Not built yet: prediction, reconciliation, interpolation and extrapolation (M2). They are marked below.

## Modules

| Module | Owns | Does not know about |
| --- | --- | --- |
| `world` | Level geometry as cells and portals, building it, finding the walls something touches | Ships, players, network |
| `sim` | Game state and rules: flight, hitting walls, bumps between ships. M3: weapons, damage, score | Network, rendering, wall-clock time |
| `net` | Messages, serialization, transport, the fake test link | Rendering, input devices |
| `server` | The authoritative sim, the level it runs in, who is playing (joining, leaving, going silent), snapshots | Rendering |
| `scene` | The `Scene` struct, the last two `Scene`s, blending them | `sim`, network, GPU |
| `render` | GPU resources, drawing the level, a blended `Scene` and its `Hud` | `sim`, network, where a `Scene` comes from |
| `client` | Window, input, the lap pilot, player settings, writing the `Scene` and its `Hud`. M2: prediction, interpolation | Server internals |
| `app` | The `main()` functions: which modules a program starts, and how they are linked up | Nothing, but it holds no game logic |

## Dependency rule

Arrows point at what a module may include. Nothing points back up.

```
app     -> everything; nothing includes app
client  -> render, scene, net, sim, world
server  -> net, sim, world
render  -> scene, world
net     -> sim (state and input types)
sim     -> world
scene   -> nothing
world   -> nothing
```

Each module is its own CMake target and sees only the headers of the modules it uses, so breaking the rule breaks the build. The rule is written once in the build, in the root `CMakeLists.txt`. `cmake/dr_module.cmake` also compiles a check into every module, which fails if a forbidden module becomes reachable by accident.

On Linux there is no `render` and no SDL. `client` and `app` build there without their window, so everything else in them is tested on both systems (decision 15). The dedicated server is a program on both.

`lab/netcode/` is not a module. It is a small program for learning netcode, which may use the modules, but none of them may use it.

## Inside a module

```
src/sim/include/sim/   headers other modules may include, as "sim/step.h"
src/sim/include/sim/sim.h   start here: what the module owns, and what to read first
src/sim/               the code, and headers private to the module
src/sim/tests/         its tests, which become the program dr_sim_tests
```

## Three shapes that everything relies on

- **`GameState` is one plain struct** in `sim`: fixed-size arrays, no pointers, trivially copyable. Saving, rewinding and comparing states stay simple because of it. A `static_assert` guards it.
- **`Link` is the only way to send bytes.** `net` has a fake one with configurable latency, jitter and loss, for tests and single-player, and one over UDP for real play. Only `udp_link.cpp` includes ENet.
- **`Scene` is the only way to show anything that changes.** `client` writes one full `Scene` per tick, and `render` draws a blend of the last two without knowing `sim` exists. Level geometry never changes, so `render` reads it from `world` once.

## One tick, end to end

Steps in *italics* arrive in M2.

1. `client` turns held keys and this tick's share of the mouse motion into an `Input`, stamped with a tick number.
2. *`client` applies it to its own ship now (prediction) and keeps it in a history.*
3. `client` sends it over the link. *It sends the last few, so one lost packet does no harm.*
4. `server` runs `sim::step` (turn, thrust, move and off the walls, then bumps between ships) with the newest input it has from each player, using the previous one again if none arrived. *How early inputs must arrive, and what happens to late ones, is to be decided before M2.*
5. `server` sends each player a `Snapshot`: the state, which ship is theirs, and how players who are gone went. *Also the last input it processed from every player.*
6. *`client` rewinds its ship to the snapshot, replays the inputs the server has not seen yet, and hides any small jump.*
7. `client` places every ship where the newest snapshot has it. *It places other ships slightly in the past, interpolated between two snapshots, and moves them over to an extrapolated place as they come near.*
8. `client` writes the result into one `Scene`, with the text and marks of the `Hud`.

Separately, at any frame rate, `render` draws a blend of the last two `Scene`s.

## Where do I find...?

Fill this with real paths as code lands. It is the most useful table on this page.

| Question | Start here |
| --- | --- |
| Where does the program start, and what is the main loop? | `src/app/dead_reckoning.cpp` for the game, `src/app/dedicated_server.cpp` for the server alone |
| What happens in one tick, on both sides? | `LocalGame::tick` in `src/app/local_game.cpp`, then `src/client/client.cpp` and `src/server/server.cpp` |
| How does a player join, leave or time out? | The list at the top of `src/net/include/net/messages.h`, then `src/server/server.cpp`. The client's half is `src/client/session.cpp` |
| What happens to the ship of a player whose packets stop? | `input_to_use` in `src/server/server.cpp` lets go of the keys first. `receive_packets`, in the same file, removes the ship later |
| Who says "Player 2 left", and for how long? | `src/client/notices.cpp` on the screen. `src/app/dedicated_server.cpp` prints it in the server's terminal |
| Where do players start? | `corner_spots` in `src/world/test_level.cpp`. `src/sim/spawn.cpp` picks one |
| How does the ship fly? | `src/sim/flight.cpp` |
| How does a ship collide with a wall? | `move_ship` in `src/sim/wall_hit.cpp`, then `deepest_contact` in `src/world/collision.cpp` |
| What happens when two ships touch? | `bump_ships` in `src/sim/bump.cpp` |
| What happens when I fire? | Not yet (M3) |
| What is in a packet? | `src/net/include/net/messages.h` |
| How do latency, jitter and loss work? | `src/net/fake_link.cpp` |
| How do packets get to another computer? | `src/net/udp_link.cpp` |
| Where is a misprediction corrected? | In the game, not yet (M2). In the lab, `lab/netcode/reconcile.cpp` |
| How is motion smooth when frames and ticks do not line up? | `src/client/tick_clock.cpp`, then `src/scene/scene_history.cpp`. For the mouse, `src/client/mouse_motion.cpp` |
| Where is the camera set, and why do I not see my own ship? | `src/client/write_scene.cpp` |
| How does a cell get drawn, or skipped? | `Renderer::draw_surfaces` in `src/render/renderer.cpp`. Nothing is skipped yet |
| Where is the level built, and where are its sizes? | `src/world/test_level.cpp`. The sizes are in `src/world/include/world/test_level.h` |
| How are rooms, tunnels and obstacles turned into cells? | `src/world/level_builder.cpp` |
| How do I see the cells while flying? | Press C. `src/render/cell_view.cpp` makes that picture |
| Which key does what? | The two tables in `src/client/device_input.cpp` |
| How do keys and the mouse become an input? | `src/client/controls.cpp` |
| How does a ship fly the lap without a player? | `src/client/lap_pilot.cpp`, started with `--fly-lap`. The lap itself is `test_level_lap` in `src/world/test_level.cpp` |
| What does a ship look like? | `src/render/ship_mesh.cpp` |
| Who draws the text, crosshair and velocity marker? | `src/client/write_hud.cpp` decides what, `src/render/hud_painter.cpp` draws it |
| Which numbers do I change to tune the feel? | `Flight` in `src/sim/include/sim/game_state.h`; the constants in `src/sim/include/sim/flight.h` and `wall_hit.h`; the mouse in `src/client/include/client/player_settings.h` |
| How does the netcode lab work? | The list at the top of `lab/netcode/netcode_lab.cpp`, then `Lab::tick` in `lab/netcode/lab.cpp` |

## Glossary

| Term | Meaning |
| --- | --- |
| Level | The place ships fly in. Never changes while playing. |
| Cell | A convex room or tunnel piece. A level is a graph of cells. |
| Face | One flat wall of a cell, floor and ceiling included. |
| Portal | A cell face that opens into another cell. |
| Cell view | The level drawn with a colour per cell and a frame around every portal. For reading and building levels, not for play. |
| Opening | Where a tunnel meets a room: a hole in the room's wall, filled by a portal. |
| Obstacle | A solid box inside a room. The cells go around it. |
| Ship | What a player flies. Named by its index in `GameState::ships`, everywhere. |
| Own ship | The ship that a client's player flies. The server owns it like every other ship, and each snapshot says which one it is. The camera sits in it, so it is not drawn. |
| Flight | The values that say how ships fly: top speed and drag. Part of the state. |
| Glide | What a ship does between letting go of thrust and stopping. |
| Contact | Where a sphere overlaps a wall, and how far. |
| Bump | Two ships that touch and push each other apart. |
| Lap | The closed path around the test level. The lap pilot flies it when there is no player. |
| Spawn spot | A place where a player can start. |
| Tick | One fixed simulation step, 1/60 s. |
| Input | One player's controls for one tick. |
| Link | One end of a connection between a client and the server. |
| Dedicated server | The server as a program of its own, `dead_reckoning_server`. |
| Join | A client's request to play. Each attempt has its own number, the join id. |
| Departure | How the last player who flew a ship went: left, or lost connection. |
| Notice | A short line about another player, such as "Player 2 left". |
| Game version | A number that stands for the source code of the rules and messages. Different numbers cannot play together. |
| Snapshot | The state the server sends to clients. |
| Scene | Everything visible that can change, as it should appear at one tick. Written by `client`. |
| Hud | What is drawn flat over the picture. Part of the Scene. |
| Velocity marker | The mark in the Hud that shows where the ship is really going. The crosshair shows where its nose points. |
| Blending | Mixing the last two Scenes to draw a frame that falls between ticks. Not the same as interpolation. |
| Pose | A position and an orientation. |
| Prediction | A client simulating its own ship ahead of the server. |
| Reconciliation | Rewinding to a snapshot and replaying unprocessed inputs. |
| Correction | How far reconciliation moves or turns the own ship from where it was predicted. Zero if the prediction was right. |
| Interpolation | Placing remote ships between two received snapshots. Done by `client`, once per tick. |
| Extrapolation | Placing a remote ship where it should be by now, by replaying its last known input. Only near the player, from M2. |
| Dead reckoning | The project name. As a technique, it is another word for extrapolation. Use that one. |

## Conventions

- **Axes:** right-handed. +X right, +Y up, -Z forward, for the world and for a ship.
- **Units:** metres, seconds, radians. Colours are linear RGB, 0..1; the shader converts them for the screen.
- **Rotations:** quaternions, always unit length, from ship space to world space. `glm::quat`'s constructor takes `(w, x, y, z)`, and they travel in that order too. Positive turns follow the right-hand rule: +X nose up, +Y nose left, +Z roll left.
- **Matrices:** column-major with column vectors, as in GLM. Named `result_from_source`, so `clip_from_world * world_from_model` reads right to left.
- **Clip space:** depth 0..1, as Direct3D has it.
- **Winding:** a face's corners run counter-clockwise when seen from the side you can see.
- **Names:** `PascalCase` types, `snake_case` functions and variables, `kPascalCase` constants, and a trailing underscore on the private members of a class. `.clang-format` settles the layout.
