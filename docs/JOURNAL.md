# Journal

**Harness:** everything in the project that steers Claude or catches its mistakes when Ludo is not watching. Guides steer beforehand (`CLAUDE.md`, the docs, the skills); sensors catch afterwards (tests, build rules).
To change it, ask "what would have caught this without me?". Claude proposes an answer, Ludo says yes or no.

## Predictions (Ludo writes, before each milestone)

Where will the agent fail or need me? Two or three guesses. Mark them right or wrong at the end.

| Milestone | Prediction | Right? |
| --- | --- | --- |
| M0 | Validating if moving the camera doesn't present artifacts such as jittering | As predicted, it was hard to ensure a jitter-free behavior without long sessions of interactive testing. In addition, we expanded the harness to include some new tests |
| M0 | Properly enforcing architecture rule and ensure everything respects boundaries | No, the implementation didn't show anything of this |
| M0 | Design and implement the module that sits between sim and render because I may not be able to properly communicate and explain my idea | No, the implementation didn't show anything of this |
| M1 | We didn't have obstacles or more complex cells so the movement won't give enough sense of control and safety without heavy tweaking | Wrong, with one exception: in the room with the tight obstacles I didn't feel safe enough in control of the ship. Everywhere else it felt good. We also didn't have to tweak much, neither the movement parameters nor the sizes and the distribution of the spaces. |
| M1 | Flying for long time, I will lose my orientation in the test level and auto-level alone won't fix it | Partly right. Without auto-level I didn't lose my orientation: the movement was tuned well, and fine-tuning it in a throwaway prototype first gave us a solid foundation. With auto-level on, I did. It worked when I stopped inside a room, but it was confusing in the tunnel that turns upwards. I wouldn't call the feature broken or wrong, though. |
| M1 | The test level that combines arenas with tunnels will make the glide feels sluggish and muddy due to the variation of scenarios | Wrong. Fine-tuning the parameters in the throwaway prototype gave us a good model, and it held up in a level with rooms of different sizes. |
| M1 | Maintain the good sense of control over the ship requires engaging with too many controls/keys | Partly right. I still don't really see the value of the keys for up and down. Maybe they are too far from the other keys, or the level design and the gameplay don't give me a reason to use them. Rolling feels similar, but there the problem isn't where the keys are: I just don't need to roll. |


## Interventions (Ludo writes the first three columns)

Every time you step in before a milestone is finished.

| Date | What made me step in | Would Claude have missed it without me? | Harness change |
| --- | --- | --- | --- |
| 2026-12-27 | (Found by Claude, not an intervention.) The normal build hid a Direct3D warning | - | `windows-debug` preset, with a test that fails on any Direct3D warning |
| 2026-12-27 | The grid seemed to subdivide while I moved the mouse in circles. Cause: uneven mouse turning, now fixed. Some extra lines remain, but that is a display effect, and we chose to keep the grid as it is | Yes. Taking part in the investigation, reading about the root cause and understanding the fix also taught me how things work and what reasoning went into the implementation | `mouse_motion_test.cpp`: an evenly moving mouse must turn the ship evenly at any frame rate |
| 2026-12-28 | The first iteration on the marker didn't work and it felt buggy. The second iteration on the feature solved all problems | After the first iteration the feature was not functionally broken, it was primarily the feeling that was communicating that was odd. I added the feature without proper design guidance so Claude didn't have checks to validate the behavior | `CLAUDE.md`: for anything new on screen that moves, look at a series of frames, not one picture. `velocity_marker_test.cpp`: the marker never leaves the screen or jumps |

## Retrospectives (Ludo writes, newest first)

Take 20 minutes after each milestone and answer four questions. Then change **one** thing in the harness.

1. **Intent:** which acceptance check did not say what I meant?
2. **Harness:** what went wrong that a test or a written rule could have caught?
3. **Trust:** were my predictions right? Where can I watch Claude less next time, and where more?
4. **Understanding:** can I find any behaviour in about a minute?

### M1: Flight

**Intent:** The velocity marker. I introduced it with the crosshair right before we started M1, and its requirements and checks were not as clear and fleshed out as those for the movement. For the movement, I wrote a list of checks, we cut part of it, and then we built a prototype to translate feeling into numbers. The marker never went through that.

**Harness:** `make_input`, which quietly changed one of its arguments. The rule against it was already there, but it had not been battle-tested in real code yet, so I think that's fair. We should assume that we refine such rules with practice.

**Trust:** Two predictions were wrong and two partly right.

Less on flight and collision numbers, more on look and feel.

**Understanding:** Not in a minute. Given three things to find, I went straight to the right file for two of them, but finding the code and understanding it took longer than that. The third took me to where the velocity marker is drawn and not to where its fading is decided, partly because one name meant two things.

The codebase is growing, so I need a good way to learn it without spending a lot of time reviewing every single line. Something to reflect on together next time.

**One change to the harness:** Whenever we introduce a new feature, small or big, we assess whether it needs a small throwaway first, to nail the requirements and write good checks. Added to `CLAUDE.md` under "How we work" on 2026-12-29.

### M0: Walking skeleton

**Intent:** The checks we had worked as intended, but one was missing. We hit some trouble with jittering movement, and an acceptance check on smooth movement could have caught it during development. We ended up fixing the code and expanding the harness.

**Harness:** The uneven mouse turning. Discussing it helped me to understand what was happening, and we ended up expanding the test coverage.

The boost. I could not figure out why the input did not affect the movement. I had forgotten to add the new field to the messages exchanged between client and server, and nothing caught it: every test still passed.

**Trust:** Only the first prediction, about jitter when moving the camera, was on point: we had to iterate a few times to get things in a good state. The other two parts were implemented correctly.

Less on module boundaries, more on how movement feels.

**Understanding:** Not at first. As suggested, I implemented a small addition, a boost on Left Shift, and extended the test coverage. I struggled to understand how an input travels from client to server and back. However, I could track the chain of calls from `dead_reckoning.cpp` to `messages.cpp` to `step.cpp`, and this helped me to grasp the overall generated code.

**One change to the harness:** Add a check, as a build failure or a runtime validation, that detects when someone changes what client and server exchange without updating the messages. For example, adding or removing a field on `Input` or `Ship`. Added on 2026-12-28, after discussing it: `messages.cpp` unpacks each struct by naming every field, so a new one breaks the build there. If it is named but still not sent, "every field of a snapshot is sent" or its twin for inputs in `messages_test.cpp` fails.

## Milestone briefs (Claude writes, newest first)

Added by the `milestone-brief` skill.

### M1: Flight (2026-12-28)

**Run it**

- Play: `build\windows\dead_reckoning.exe`. The tuning keys are listed on the screen.
- Look for holes in the level: `build\windows\dead_reckoning.exe --check-holes`
- Build and test: the same commands as in M0.

**What exists now**

- A ship with thrust, drag and a glide, at the values Ludo chose. It slides along walls and bounces off them a little.
- A loop of four rooms and four tunnels, about 300 m long. A test pilot flies it in 18 s.
- Mouse turning that is exact at any frame rate, and keys that turn softly.
- A crosshair, a velocity marker, and flight values that can be changed while flying.
- A cell view, on C, that shows how the level is cut into cells.

**Read these, in this order**

1. `src/sim/step.cpp:10`: a tick for one ship is turn, thrust, move.
2. `src/sim/flight.cpp:47`: the whole feel of the ship is one line, where the velocity is pulled towards a target.
3. `src/sim/wall_hit.cpp:24`: short steps, then push out. Notice that nothing here knows about doorways or columns.
4. `src/world/level_builder.cpp:150`: how a room is cut around its obstacles.
5. `src/client/controls.cpp:25`: from keys and mouse to an `Input`. The mouse and the keys are treated differently on purpose.

**Decisions**

- 16: flight is thrust against drag, with one drag value.
- 17: the flight values are in `GameState`, and tuning writes them straight into the server.
- 18: hitting a wall means short steps and pushing out, not a sweep.
- 19: rooms are cut into cells around their obstacles, in code.
- 20: the mouse asks for an exact angle, and only keys turn softly.
- 21: the HUD is data in the `Scene`, and `render` draws it with Dear ImGui.
- 22: the ship carries the light.
- 23: functions with a result do not also change their arguments.

**Weak spots**

- The sizes were judged alone, in an empty level. A second ship or objects in the way may change what feels right.
- Capturing the mouse is tested with SDL's dummy window only. Ludo checked it by hand in the real one on 2026-12-28.
- The sharp corner turns up, not sideways. That is what closes the loop. Ludo flies it at full speed.
- The straight tunnel follows from the curve's radius, so the two lengths cannot be chosen apart.
- Everything is drawn every frame, seen or not. That is fine for 74 cells, and portals are ready for skipping.
- The flight values are forgotten when the game closes. New defaults have to be written into the code.
- `set_flight` goes around the network, so tuning will not work against a separate server in M2.
- Other ships are still drawn as a 1 m box, but collide as a 2 m sphere. Nobody sees one before M2.

**Try it by hand**

Put a column in the tall room, with its width in `TestLevelSizes` like the others. Think about where the shaft comes in: if the column cuts that opening, the game refuses to start and says why. When it works, you can fly around it, and all tests pass, including the hole check and the lap.

### M0: Walking skeleton (2026-12-27)

**Run it**

- Play: `build\windows\dead_reckoning.exe`
- Screenshot: `build\windows\dead_reckoning.exe --screenshot shot.png`
- Build and test on Windows: `cmake --workflow --preset windows`, then `windows-debug`
- Build and test in WSL2, from `~/dead-reckoning`: `cmake --workflow --preset linux`, then `linux-asan` and `linux-tsan`

**What exists now**

- One lit room and a ship without physics that carries the camera.
- A server and a client in one process. They exchange real packets through a fake link with latency, jitter and loss.
- A 60 Hz sim under any frame rate. The picture is a blend of the last two Scenes.
- Eight modules. Including one that the dependency rule forbids breaks the build.

**Read these, in this order**

1. `src/app/local_game.cpp:12`: a whole tick, both sides, in five steps. Client and server share only the link.
2. `src/sim/step.cpp:35`: the game as a function. No clock, no network, nothing hidden.
3. `src/net/fake_link.cpp:14`: a bad network in two short functions. Its clock only moves when told to, so tests repeat exactly.
4. `src/scene/scene_history.cpp:23`: your module between sim and render. Notice that it knows neither.
5. `CMakeLists.txt:26`: the dependency rule. `cmake/dr_module.cmake` explains why the links are `PRIVATE`.

**Decisions**

- 10: an `app` module holds the programs.
- 11: the M0 camera is a placeholder ship in `sim`.
- 12: shaders are compiled by the SDK's `dxc`; the client is Direct3D 12 only.
- 13: `render` never sees `sim`. Replaced by 14.
- 14: a `scene` module sits between the game and `render`.
- 15: `client` and `app` build on Linux without their window.

**Weak spots**

- Flight is fake: the ship starts and stops at once, passes through walls, and is 1.41 times as fast on a diagonal.
- There is no server program yet. Linux builds the server as a library and tests it; a program comes with UDP in M2.
- Players cannot join over the link or leave. `LocalGame` adds the one player directly.
- The thread sanitizer passes, but the game has no threads, so that says nothing about our code yet.
- Frames are not perfectly even: at 165 Hz, one was more than 2 ms off about every 3 seconds. Measured once, cause unknown, and no test covers it.
- No test compares the picture. Direct3D's warnings are checked; whether the room looks right is checked by eye.
- Nothing runs the Linux checks by itself. The WSL2 clone is separate and must first be brought up to date.

**Try it by hand**

Add a boost: while Left Shift is held, the ship flies twice as fast. The key must travel the whole way: device, `Input`, packet, `sim`. Extend the tests in `messages_test.cpp` and `step_test.cpp` first. When it works, you fly faster with Shift held, and all tests pass on both systems. Use a branch: whether the game keeps a boost is for M1.
