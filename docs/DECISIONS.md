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

## 11. The M0 camera is a placeholder ship in `sim` (The ship is real since 16)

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

## 16. Flight is thrust against drag, with one drag value

- **Choice:** velocity is pulled towards the speed the player asks for, along an exponential. Top speed 29 m/s and drag 2.5 per second. Ludo chose both by flying the finished level. An empty room had led to 25 and 2.9, which is a shorter glide.
- **Why:** one formula gives the fast launch, the glide and the stop. Velocity is in world space, so a glide keeps its direction while the nose turns: that is what feels heavy.
- **Axes add up:** flying diagonally on three axes is 1.5 times as fast, as in Descent. It is a skill, not a bug.
- **Gave up:** a launch and a glide that can be tuned apart. That would need a different drag with and without thrust.
- **Change if:** a ship should launch hard and still glide far.

## 17. The flight values are in `GameState`, and tuning writes them straight into the server

- **Choice:** `Flight` is part of the state and travels in every snapshot. `LocalGame::set_flight` changes it.
- **Why:** both sides must fly with the same numbers, or prediction goes wrong in M2. It costs 8 bytes per snapshot.
- **The shortcut:** `set_flight` skips the link, and works only with the server in the same process. A message would let any client change the rules.
- **Change if:** ships get different values (customization). Then each `Ship` has its own `Flight`.

## 18. Hitting a wall: move in short steps, then push out

- **Choice:** the ship moves at most half its radius at a time. After each step it is pushed out of the wall it overlaps most, until it is free.
- **Why:** it is short, and doorways, columns and flat walls made of many faces need no special cases. A step shorter than the radius cannot pass through a wall at any speed.
- **Gave up:** exact times of impact, as in a sweep test ("collide and slide"). A fast ship notices a wall up to one step late. On a flat wall that changes nothing, but on an edge it changes the angle: clipping the same edge at 25 m/s pushed the ship aside at 4 or at 10 m/s, depending on where the step ended.
- **Edges throw the ship aside:** hitting one at full speed turns up to 15 m/s sideways. Ludo flew it and kept it. A lower bounce would hardly change it.
- **Change if:** projectiles need it. They are small and fast, so M3 will want a sweep for them.

## 19. Rooms are cut into cells around their obstacles, in code

- **Choice:** `add_room` takes obstacles and openings and makes the cells. The test level is C++ with one struct of sizes.
- **Why:** a cell must be convex, so a column cannot stand in one. Cutting by hand would be slow and full of mistakes. Changing a size moves the rest of the level.
- **Gave up:** slanted rooms and obstacles, and the text file from decision 5, until a second level needs it.
- **Change if:** M4's level needs shapes other than boxes.

## 20. The mouse asks for an exact angle, and only keys turn softly

- **Choice:** `Input::turn` is in rad/s. The client softens turning by keys over about 0.1 s. `sim` only caps the speed, far above what a hand does.
- **Why:** with a low cap, a fast flick turned the ship less far than a slow one. Any smoothing of the mouse makes aiming worse.
- **One sensitivity by default:** pitch and yaw can differ, but Ludo tried it and it felt weird.
- **Gave up:** a ship whose weight can be felt in its turning. Ludo tried a cap and felt nothing until it spoiled his flicks.

## 21. The HUD is data in the `Scene`, and `render` draws it with Dear ImGui

- **Choice:** `client` writes a `Hud`: text, crosshair, velocity. Only `HudPainter` knows ImGui.
- **Why:** it keeps `Scene` the only way to show anything that changes, and `write_hud` is tested without a GPU.
- **Gave up:** sliders and buttons. M2's debug panel needs them, and will have to let ImGui see the mouse.

## 22. The ship carries the light

- **Choice:** one light, at the camera.
- **Why:** one fixed lamp cannot light a level this size, and nobody has designed lighting yet.
- **Change if:** M3's projectiles light the tunnel (decision 7), or M4 designs a level.

## 23. Functions with a result do not also change their arguments

- **Choice:** `ship = turn_ship(ship, input)`, not `turn_ship(ship, input)` with a reference. `step` does the same with the whole `GameState`.
- **With two results:** return a small named struct. `make_input` returns the `Input` and the `KeyTurn` for the next tick, and `divide_mouse_motion` the motion per tick and what remains. Ludo chose this over splitting `make_input` in two: calling the halves in the wrong order would build, and make the keys a tick late.
- **Not covered:** functions that return nothing, such as `send_input`, clearly exist to change something. So does `add_player`, which only returns whether it worked. Reading from a `ByteReader` moves it on, as with any stream.
- **Why:** the call shows what changes. For `step` it is also needed: in M2 the client keeps old states and replays inputs on them, so a tick must not damage the state it starts from.
- **The trap:** forgetting the assignment would do nothing. The functions are `[[nodiscard]]`, so that does not build. With two results, the compiler cannot tell that one was not stored.
- **Change if:** the state grows so large that the copies show up in a profile.

## 24. The netcode lab uses the game's link, but its own dots, messages and window

- **Choice:** the lab reuses `FakeLink`, the byte stream and `TickClock`. Its state is two numbers, and it draws with Dear ImGui on SDL's 2D renderer.
- **Why:** the network behaves as in the game's tests, so what Ludo learns there holds in M2. Everything else is small enough to read in one sitting.
- **Dots have no glide:** a glide softens starts and stops, which is where lag shows.
- **The remote player has no link:** the server moves it by a fixed pattern. The lab only shows how it looks from the client's side.
- **Gave up:** sharing the client and server code with M2. It will be written again there, for ships.

## 25. In the lab, the remote dot is shown a fixed 100 ms behind the newest snapshot, on its own clock

- **Choice:** the client keeps a second of snapshots and a clock, `shown_tick`, 6 ticks behind the newest one. The clock runs by itself, and each tick corrects 2% of its error.
- **Why a clock:** the newest snapshot arrives unevenly. Tied to it directly, the dot stutters as if there were no interpolation. A test fails if someone does that.
- **Why 100 ms:** with a snapshot every tick, it covers 50 ms of jitter and 20% loss without a stall. At the far end of the sliders the dot still stalls now and then.
- **Gave up:** the remote dot is 100 ms older than it needs to be on a good link. After a change of latency, the clock takes a second or two to settle.
- **Change if:** M2 needs less delay. Then measure the jitter and set the delay from it.

## 26. In M2, another ship is interpolated from afar and extrapolated near the player

- **Choice:** within 15 m between the two spheres, the ship moves over from its interpolated place to its extrapolated one, and is all the way there at 2 m. Extrapolating is a replay of `sim::step`: the newest snapshot, the player's own inputs since, and the other player's last known input. The player's own bounce comes out of the same replay.
- **Why not only interpolation:** the player sees their own ship now and the other one about 0.2 s ago, half of it the round trip. Head-on they bounce off a ship still 5 m away. Ludo found that broken, and less interpolation delay cannot fix it.
- **Why not only extrapolation:** a guess is wrong whenever the other player changes keys, by up to 0.55 m after 100 ms, and the ship then slips. Fights happen at a distance, where an even picture matters more.
- **Why 15 m:** Ludo saw little difference between the distances. Nearer, the ship seems to lunge: 40 m/s at 15 m and about 50 at 10 m, for a real 28. Farther, it slips where the player may be aiming.
- **Gave up:** snapshots must carry every player's last input. A ship that turns away at the last moment may still throw the player back, and is then corrected.
- **Change if:** aiming in M3 suffers from it, or jitter and loss make the guess worse than the 1.3 m in the check.

## 27. ENet only carries packets, and finds out who is at the other end

- **Choice:** everything we send is one unreliable, unsequenced ENet packet: plain UDP. Joining, leaving and timing out are our own messages over a `Link`.
- **Why:** the fake link and the real one then behave alike, so joining and leaving are tested under loss without a network. Waiting for a lost packet to be resent would hold up the newer ones behind it.
- **The trap:** ENet drops unreliable packets by itself when the round trip grows ("throttling"). On a link with jitter that only adds loss, so it is switched off.
- **Two timeouts:** `server` gives up on a player after 5 s, ENet on a connection after 6 s. So `server` decides who is in the game.
- **Gave up:** IPv6, which ENet does not know.
- **Change if:** something must arrive for certain and cannot simply be repeated.

## 28. The game version is worked out from the source code

- **Choice:** the build makes a number from the contents of `world`, `sim`, `net` and `server`, without their tests. A client sends it when it joins, and the server refuses another number and tells its own.
- **Why:** a number that somebody has to raise by hand will be forgotten, and then two programs disagree in silence. The name of a commit misses changes that are not committed yet, which is when most builds are made.
- **Not in it:** `client`, `scene`, `render` and `app`. The server cannot tell how a client is made, so a change of colour does not need a new server.
- **Gave up:** any change to those four modules needs both programs built again, even a comment.
- **Change if:** players keep different versions for long, so that some of them should still be able to play together.

## 29. Two ships bump after both have moved, and walls have the last word

- **Choice:** once per tick, ships that overlap are each pushed back by half, and then off the walls. This repeats until nothing overlaps, at most 12 times. All ships weigh the same.
- **Why:** it is the same "move, then push out" as for walls (decision 18). At full speed two ships close in by 1 m per tick, much less than the 3 m between their middles when they touch, so they cannot pass through each other.
- **Order matters:** the walls come right after each push, so a ship squeezed against a wall stays inside, and the ship that pushes gives way.
- **Gave up:** the exact moment of touching. When two ships brush past each other, the angle at which they part depends a little on where the tick ended.
- **Change if:** glancing bumps feel random, or ships get different weights.
