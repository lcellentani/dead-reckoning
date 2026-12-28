# Roadmap

**Current milestone: M0**

Each milestone ends with something Ludo can run. The checks for M2 and M3 are drafts for him to rewrite when he gets there. Networking comes second because it shapes everything after it.

## M0: Walking skeleton

One thin line through every module.

- [x] A window shows one lit room, and a free camera moves in it.
- [x] `sim::step` runs at a fixed 60 Hz, separate from the frame rate.
- [x] Client and server run in one process and exchange real messages through the fake link.
- [x] One command builds everything on Windows; one builds the server and tests on Linux.
- [x] Headless tests run with one command on both systems, and under sanitizers on Linux.
- [x] One command runs the client on scripted input and saves a screenshot.
- [x] The dependency rule is enforced by CMake targets.

## M1: Flight

A ship flies through a small tunnel level with full six degrees of freedom.

**Ludo writes these checks before M1 starts. Claude challenges them, but does not write them.** A good check can be answered yes or no by someone who was not in the conversation. Cover:

- [ ] Movement: acceleration is high at launch, then rapidly tapers into a terminal velocity
- [ ] Movement: drag is proportional to your current velocity and your net acceleration shrinks as you speed up. Aim for three distinct feelings:
* from0 to 50% speed: feels explosive and immediate; if you tap strafe to dodge a plasma bolt, the ship snaps out of the way almost instantly.
* from 50% to 100% speed: as drag catches up to thrust, the acceleration flattens out; you feel like you're pushing through a thick medium—giving the ship a sense of weight and mass without making it feel slow.
* on release: when you let go of the key, the ship glides forward roughly half a ship-length to a full ship-length before coming to rest; tt never stops on a dime.
- [ ] Movement: forward thrust is the strongest.
- [ ] Movement: reverse is noticeably weaker (roughly 60–75% of forward), which prevents players from comfortably backpedaling through entire levels.
- [ ] Movement: strafe (Left/Right) and slide (Up/Down) are slightly snappier than reverse—usually around 75–90% of forward—because dodging sideways is the core defensive loop.
- [ ] Movement: each translational axis (Forward, Strafe, Slide Up/Down) applies its own acceleration independently, and the resulting velocity vector is not clamped to the single-axis maximum speed.
- [ ] Movement: when you release a thrust key, the ship does not drift forever; it decelerates smoothly to a dead stop within roughly 0.5 to 1.0 seconds.
- [ ] Movement: when you release a rotate key, the ship should stop with a short settling window so that the crosshair doesn't overshoot when aiming
- [ ] Movement: apply damping per axis in using exponential decay: velocity *= exp(-drag * dt).
- [ ] Movement: there is a toggle that enable the "auto-level": if the player stops provindig roll input, the ship gently rolls back to align its local Up vector with the world's +Y axis; leaned slightly faster and more arcade-like, with a tighter camera and optional horizon-locking, making it feel a bit closer to an FPS in zero-G.
- [ ] Movement: apply player rotation inputs as local-space incremental rotations: multiply the current orientation quaternion on the right by the delta rotation quaternion for that frame.
- [ ] Movement: re-normalize the quaternion periodically to prevent floating-point drift.
- [ ] Controls: mouse look bypasses OS pointer acceleration and frame-rate dependency (same physical mouse distance = same rotation angle at 60 FPS and 240 FPS).
- [ ] Controls: Pitch (Y) and Yaw (X) sensitivity can be adjusted separately.
- [ ] Controls: toggling `Invert Y` flips pitch cleanly for mouse and gamepad independently (so inverting a joystick/gamepad stick doesn't accidentally invert the mouse in menus or vice versa).
- [ ] Controls: common multi-key chords used for "trichording" (e.g., W + D + Space + Q + Shift) register simultaneously without ghosting or dropping inputs.
- [ ] Controls: capture the mouse when the game window acquires focus.
- [ ] Controls: OS mouse icon is hidden when the game has captured the mouse.
- [ ] Controls: release mouse capture when the game window loses focus. As a result, the ship should enter the decelerate phase as it thrust or rotation keys have been release.
- [ ] Controls: players can seamlessly combine keyboard + mouse, dual-stick gamepad, or HOTAS/joystick without one device locking out the others.
- [ ] Controls: support binding at least two inputs per action (e.g., Q/E and Mouse Wheel or extra mouse buttons for Roll).
- [ ] Controls: attempting to bind an already-used key either warns the player or cleanly swaps/unbinds the previous action instead of silently triggering both.
- [ ] Level: corridors are comfortably wider than the ship's collision diameter (maybe 3x or 4x) so players can strafe and dodge incoming fire without constantly scraping both walls.
- [ ] Level: levels use vertical shafts, spiral ramps, and stacked rooms—never feeling like a flat 2D floor plan extruded upward.
- [ ] Level: tight, high-speed tunnels regularly open into larger multi-tiered rooms (arenas) that give players room to circle-strafe, trichord, and read enemy positions.
- [ ] Level: dead-end nooks, sharp acute corners, or overhanging struts are wide enough that the ship can always turn around or back out cleanly.
- [ ] Level: distinct color palettes, lighting temperatures, or unique geometric props differentiate major zones so players know where they are even when flying upside down.
- [ ] Collision: you should be able to roll freely right next to a wall without a wing or gun barrel snagging on geometry.
- [ ] Collision: flying diagonally across flat walls composed of multiple adjacent triangles or portal segments produces zero micro-bounces, jitter, or sudden stops.
- [ ] Collision: scraping the edge of a doorway or pillar gently pushes the ship into the opening rather than bringing velocity to zero.
- [ ] Collision: when hitting a wall at an angle, only the velocity component perpendicular to the wall normal is removed (or gently reflected). The tangential component is preserved so the ship slides effortlessly along the surface.
- [ ] Collision: pressing thrust directly into a wall while also strafing does not glue the ship in place; you continue to slide at full tangential speed.
- [ ] Collision: head-on impacts produce a mild, predictable bounce back from the surface—just enough to give physical weight without violently throwing you across the room.
- [ ] Collision: scraping a wall with your hull does not inject unwanted angular velocity (pitch/yaw/roll) into your ship. Your crosshair must stay steady on your target even while grinding along a corridor wall.
- [ ] Collision: at maximum combined speed, the ship cannot clip through thin walls, doors, or sharp corners—even during a frame-rate drop.
- [ ] Collision: getting pinned between two walls meeting at an acute angle (or between a closing door and a floor) resolves cleanly without jittering violently, exploding your velocity to infinity, or ejecting you outside the level geometry.
- [ ] Collision: sliding doors never crush or trap the ship; either the door pushes the ship gently out of the threshold or reverses/pauses when obstructed.
- [ ] Collision: colliding with enemies or other players in multiplayer transfers a crisp, mutual impulse so both ships bounce apart cleanly rather than overlapping or passing through each other.
- [ ] Tuning: 
- [ ] What only Ludo can judge: the "game feel" is a heavy hovercraft on wet ice with massive, instantaneous thrusters; not a spaceship in a vacuum, and not a person running on a floor
- [ ] What only Ludo can judge: when you are flying left at full speed and press right, you aren't just stopping; you are combining your new thrust with the drag fighting your old velocity. That makes direction changes feel remarkably crisp and elastic—almost like bouncing off an invisible bungee cord

## Lab: netcode on a line

Ludo has not written netcode before. This small program exists so he can judge M2. Two dots move on a line: one is his, one is remote. It lives in `lab/netcode/`, and no game code depends on it.

- [ ] Sliders for latency, jitter and packet loss.
- [ ] Separate switches for prediction, reconciliation and interpolation.
- [ ] It draws where the server thinks each dot is, next to where the client draws it.
- [ ] **Ludo judges:** he can say what each switch fixes, and predict what breaks before turning it off.

## M2: Two ships

- [ ] A dedicated server in WSL2 and two Windows clients run as separate processes and connect over UDP.
- [ ] Own ship is predicted and reconciled; the other ship is interpolated.
- [ ] A test with 100 ms round trip, 20 ms jitter and 5% loss keeps the predicted ship within an agreed error of the server.
- [ ] A debug panel shows round trip, loss, and size of corrections, and can add fake lag live. It has the same three switches as the lab.
- [ ] Joining, leaving and timing out work.
- [ ] **Ludo judges:** flying at 100 ms feels the same as offline.

## M3: Combat

- [ ] One primary weapon and one homing missile.
- [ ] Shields, death, respawn, score.
- [ ] Firing feels instant on the shooter's screen; the server decides hits.
- [ ] Hit, damage and death have clear visual and sound feedback.

## M4: A game

Starts with a decision: co-op against AI enemies, or player-versus-player deathmatch. Make it after playing M3, record it in `docs/DECISIONS.md`, then write the checks. Either way:

- [ ] A session runs from joining to a result screen.
- [ ] One level is designed for playing, not for testing.
- [ ] Two machines play a full session over a real network.
- [ ] **Ludo judges:** someone else asks to play again.

## Not in this version

Accounts, matchmaking, NAT traversal, a level editor, a campaign, anti-cheat beyond server authority. Internet play means a server with a reachable address.
