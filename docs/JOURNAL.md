# Journal

## Predictions (Ludo writes, before each milestone)

Where will the agent fail or need me? Two or three guesses. Mark them right or wrong at the end.

| Milestone | Prediction | Right? |
| --- | --- | --- |
| M0 | Validating if moving the camera doesn't present artifacts such as jittering | As predicted, it was hard to ensure a jitter-free behavior without long session of interactive testing. In addition, we expanded the harness to include some new test |
| M0 | Properly enforcing architecture rule and ensure everything respects boundaries | |
| M0 | Design and implement the module that sits between sim and render because I may not be able to properly communicate and explain my idea | |


## Interventions (Ludo writes the first three columns)

Every time you step in before a milestone is finished.

| Date | What made me step in | Worth it? | Harness change |
| --- | --- | --- | --- |
| 2026-12-27 | (Found by Claude, not an intervention.) The normal build hid a Direct3D warning | | `windows-debug` preset, with a test that fails on any Direct3D warning |
| 2026-12-27 | The grid seemed to subdivide while I moved the mouse in circles. Cause: uneven mouse turning, now fixed. Some extra lines remain, but that is a display effect, and we chose to keep the grid as it is | | `mouse_motion_test.cpp`: an evenly moving mouse must turn the ship evenly at any frame rate |

## Retrospectives (20 minutes, after each milestone)

1. **Intent:** which acceptance check did not say what I meant?
2. **Harness:** did any mistake happen twice?
3. **Trust:** were my predictions right? Where should I loosen or tighten?
4. **Understanding:** can I find any behaviour in about a minute?

Then change **one** thing in the harness and write it here.

## Milestone briefs (Claude writes, newest first)

Added by the `milestone-brief` skill.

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
