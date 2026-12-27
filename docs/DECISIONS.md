# Decisions

Newest last. Each entry: what we chose, why, what we gave up, and what would change our mind. Keep each one under ten lines. When a decision is replaced, mark the old entry "Replaced by N" and leave it in place.

## 1. C++20 for a Windows client and a Windows/Linux headless server

- **Choice:** clang, CMake, Ninja. The Linux server builds and runs in WSL2.
- **Why:** Ludo reads C++ fluently, so his attention goes to directing the agent. The Linux build catches portability mistakes and gives us address, undefined-behaviour and thread sanitizers.
- **Gave up:** learning a new language, and a web client. Browsers have no raw UDP, and a tab cannot host a match.
- **Change if:** a web version becomes a goal. Then `net` needs a WebTransport link and `render` needs a WebGPU version.

## 2. Small libraries, no engine

- **Choice:** SDL3 (window, input, audio, GPU API), ENet (UDP), GLM (maths), Dear ImGui (debug panels), doctest (tests). Fetched by CMake FetchContent at pinned versions.
- **Why:** an engine would hide the architecture we want to understand.
- **Gave up:** ready-made tools, asset import and an editor. ENet has no encryption.
- **Change if:** strangers play over the internet. Then look at Valve's GameNetworkingSockets.

## 3. Authoritative server with client prediction

- **Why:** it suits a fast shooter over the internet, resists simple cheating, and gives one source of truth when debugging.
- **Gave up:** the simplicity of peer-to-peer or lockstep. Lockstep would also need bit-exact floating point on every machine.
- **Consequence:** `sim` stays free of time, I/O and rendering from the first commit. Single-player is a server with one client. Multiplayer is not added later.

## 4. First version: projectile weapons only

- **Why:** it avoids lag compensation, where the server rewinds the world to check a hit. Shots can also be seen and dodged. This is a simplification, not a genre rule: Descent's Vulcan cannon was close to instant.
- **Gave up:** railgun-style weapons in the first version.
- **Change if:** playtests need an instant-hit weapon.

## 5. Levels are convex cells joined by portals

- **Why:** it fits tunnels and rooms, makes collision local to a cell and its neighbours, and gives visibility almost for free. Cells can be written by hand in a text file.
- **Gave up:** arbitrary meshes from a 3D modelling tool.
- **Change if:** level building becomes the bottleneck.

## 6. Co-op or PvP stays open until M3 is played

- **Why:** both need the same core: flight, weapons, damage and networking.
- **Consequence:** match rules (teams, scoring, win condition, respawn) stay separate from flight, weapons and damage in `sim`, so choosing a mode does not touch them. Build no mode system before there is a second mode.
- **Gave up:** early work on what is specific to one mode: enemy AI for co-op, fairness under lag for PvP.

## 7. An old-school look, and a small renderer

- **Choice:** textured low-polygon levels, simple lights, fog, bright projectiles that light the tunnel. HLSL shaders compiled at build time.
- **Why:** it matches the original games, keeps `render` small, and keeps attention on flight and networking.
- **Gave up:** shadows and ambient occlusion in the first version. If added later, use the simplest technique that looks right. Ray tracing is not a goal.
- **Consequence:** the agent writes the renderer. Ludo judges the picture.

## 8. Game state is one plain struct, no ECS

- **Choice:** fixed-size arrays of plain structs. No pointers, no heap allocation, trivially copyable.
- **Why:** prediction saves, rewinds and replays the state many times a second. Here a save is a copy.
- **Gave up:** flexible composition of entities. Limits on ships and projectiles are fixed at compile time.
- **Change if:** co-op needs many kinds of enemies and the structs become awkward.

## 9. Our own collision: a sphere against cell walls

- **Why:** it is small and central to how flight feels.
- **Gave up:** a physics engine such as Jolt. No stacking, joints or debris that collides.

## 10. An `app` module holds the programs

- **Choice:** `app` contains only the `main()` functions. It may include every module, and nothing may include it.
- **Why:** single-player runs a server and a client in one process, but neither module may include the other. Something above both has to start them.
- **Gave up:** nothing much; one more module on the map. If logic starts to collect in `app`, it belongs elsewhere.

## 11. The M0 camera is a placeholder ship in `sim`

- **Choice:** the camera follows a ship that `sim::step` moves. Input goes over the link and the view comes back in snapshots.
- **Why:** a camera moved by the client alone would leave the sim and the messages carrying nothing real.
- **Gave up:** instant controls until M2 adds prediction. M0 and M1 fly with whatever latency the link is set to, zero by default.

## 12. Shaders are compiled by the Windows SDK's `dxc`; the client is Direct3D 12 only

- **Why:** the SDK is already required to build on Windows, so this adds no dependency. SDL's GPU API does not compile HLSL itself.
- **Gave up:** the SDL Vulkan and Metal backends, so no Linux or macOS client.
- **Change if:** a client is wanted on another platform. Then look at SDL_shadercross.

## 13. `render` draws a `Scene` and never sees `sim` (Replaced by 14)

- **Choice:** `Scene` is a plain struct owned by `render` with everything one frame needs: camera, ship transforms, lights. `client` fills it from the game state every rendered frame.
- **Why:** CMake cannot enforce "read only", but it can enforce "not at all". Rendering also runs at any rate over a 60 Hz sim, and `render` can be tested with a handmade `Scene`.
- **Interpolation stays in `client`:** each object is on its own timeline (own ship predicted, others in the past, corrections fading out). That is netcode, so `Scene` arrives already interpolated.
- **Gave up:** a new visible thing touches three places: `sim`, the code that fills `Scene`, and `render`.
- **Change if:** rendering moves to its own thread. Then buffer two or three `Scene`s between the threads.

## 14. A `scene` module sits between the game and `render`

- **Choice:** `client` writes one full `Scene` per tick. `scene` keeps the last two and blends them; `render` asks for a blend at any frame rate. As in 13, `render` never sees `sim`.
- **Why:** netcode timing stays in `client`, which works out where everything appears once per tick. Blending needs no GPU, so in its own module it is tested headless on Linux.
- **Full copies, not per-object updates:** we have a few dozen objects and most move every tick. `render` can also skip ticks safely. Each object has an id; an id in only one `Scene` was just created or is gone.
- **Gave up:** the picture runs up to one tick behind, and other ships are smoothed twice. An object that lives and dies between two `Scene`s is never seen; from M3, counters must cover that.
- **Change if:** there are thousands of objects, or rendering moves to its own thread.

## 15. `client` and `app` build on Linux without their window

- **Choice:** on Linux, CMake leaves out `render`, SDL and the few files that need them. The rest of `client` and `app` is built and tested there.
- **Why:** the network tests run a server and clients in one process, and the sanitizers that matter run on Linux. Prediction will live in `client`, so `client` has to be there too.
- **Consequence:** a file that needs a window goes in the `if(WIN32)` part of its module's `CMakeLists.txt`. Including SDL anywhere else breaks the Linux build.
- **Gave up:** `client` is not quite the same library on both systems.
