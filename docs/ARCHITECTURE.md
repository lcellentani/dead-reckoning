# Architecture

Status: **planned**. No code exists yet. Remove this line at the end of M0, once the map matches the code.

Reading this page should take five minutes. If it grows past that, cut it.

## The idea in one paragraph

The game is a function: `step(state, inputs) -> state`, run 60 times a second. The server runs it and is always right. Each client runs the same function early for its own ship, so controls feel instant, and corrects itself when the server disagrees. Everything else is either getting inputs in or getting pixels out. Single-player is a server and a client in one process, so there is only one code path.

## Modules

| Module | Owns | Does not know about |
| --- | --- | --- |
| `world` | Level geometry, cells and portals, collision queries | Ships, players, network |
| `sim` | Game state and rules: flight, weapons, damage, score | Network, rendering, wall-clock time |
| `net` | Messages, serialization, transport, the fake test link | Rendering, input devices |
| `server` | The authoritative sim, connected players, snapshots | Rendering |
| `scene` | The `Scene` struct, the last two `Scene`s, blending them | `sim`, network, GPU |
| `render` | GPU resources, drawing a blended `Scene` and the level | `sim`, network, where a `Scene` comes from |
| `client` | Window, input, prediction, interpolation, writing the `Scene`, HUD | Server internals |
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

Each module is its own CMake target, so breaking the rule breaks the build.

## Three shapes that everything relies on

- **`GameState` is one plain struct** in `sim`: fixed-size arrays, no pointers, trivially copyable. Saving, rewinding and comparing states stay simple because of it. A `static_assert` guards it.
- **`Link` is the only way to send bytes.** `net` has two versions: ENet for real play, and a fake one with configurable latency, jitter and loss for tests and single-player. Only the ENet version includes ENet.
- **`Scene` is the only way to show anything that changes.** `client` writes one full `Scene` per tick, and `render` draws a blend of the last two without knowing `sim` exists. Level geometry never changes, so `render` reads it from `world` once.

## One tick, end to end

1. `client` samples devices into an `Input`, stamped with a tick number.
2. `client` applies it to its own ship now (prediction) and keeps it in a history.
3. `net` sends the last few inputs, so one lost packet does no harm.
4. `server` runs `sim::step` with every player's input for that tick.
5. `server` sends a `Snapshot`: the state plus the last input it processed per player.
6. `client` rewinds its ship to the snapshot, replays the inputs the server has not seen yet, and hides any small jump.
7. `client` places other ships slightly in the past, interpolated between two snapshots.
8. `client` writes the result into one `Scene`.

Separately, at any frame rate, `render` draws a blend of the last two `Scene`s.

## Where do I find...?

Fill this with real paths as code lands. It is the most useful table on this page.

| Question | Start here |
| --- | --- |
| How does the ship fly? | |
| How does a ship collide with a wall? | |
| What happens when I fire? | |
| What is in a packet? | |
| Where is a misprediction corrected? | |
| How does a cell get drawn, or skipped? | |
| Which numbers do I change to tune the feel? | |

## Glossary

| Term | Meaning |
| --- | --- |
| Cell | A convex room or tunnel piece. A level is a graph of cells. |
| Portal | A cell face that opens into another cell. |
| Tick | One fixed simulation step, 1/60 s. |
| Input | One player's controls for one tick. |
| Snapshot | The state the server sends to clients. |
| Scene | Everything visible that can change, as it should appear at one tick. Written by `client`. |
| Blending | Mixing the last two Scenes to draw a frame that falls between ticks. Not the same as interpolation. |
| Prediction | A client simulating its own ship ahead of the server. |
| Reconciliation | Rewinding to a snapshot and replaying unprocessed inputs. |
| Interpolation | Placing remote ships between two received snapshots. Done by `client`, once per tick. |
| Dead reckoning | The project name. As a technique, it means guessing a remote ship's position from its last known velocity. We interpolate instead, so do not use the term for that. |

## Conventions

To fix in M0 and record here: handedness and axes, units, quaternion order, matrix layout.
