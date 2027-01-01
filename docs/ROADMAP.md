# Roadmap

**Current milestone: M2**, started on 2026-12-31.

Each milestone ends with something Ludo can run. The checks for M3 are a draft for him to rewrite when he gets there. Networking comes second because it shapes everything after it.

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

A ship flies through a small test level with full six degrees of freedom.

Ludo drafted these checks (commit `317fc6b`), flew a throwaway version to find the numbers (branch `try-flight`, not to be merged), and agreed the cuts with Claude, who rewrote the list. What was cut is under "Parked checks".

The numbers are the starting defaults, with drag at 2.5 per second and the mouse at 0.052 degrees per count. Ludo chose them by flying the finished level; the throwaway had led to 25 m/s, 2.9 and 0.047. If tuning changes one, change it here in the same commit. The ship collides as a sphere 2 m across. "Stopped" means below 2% of forward top speed.

**Movement**, each measured by a headless test, within 5%

- [x] Forward top speed is 29 m/s. Strafe and slide reach 80% of it, reverse 65%.
- [x] From rest at full forward thrust, the ship reaches half its top speed in 0.28 s and 90% in 0.92 s.
- [x] Released at full forward speed, it stops in 1.57 s after gliding 11.1 m, then comes to a complete rest.
- [x] Axes add up: forward, strafe and slide together reach 1.5 times the forward top speed.
- [x] Turning the nose during a glide does not change the direction of the glide.
- [x] After a turn or roll key is released, the ship stops turning within 0.15 s and never swings back.
- [x] Auto-level can be switched on and off, and starts off. When on, with no roll input, a ship rolled by 90° is level with the world's +Y within 2 s without overshooting. It does nothing while the nose points straight up or down.

**Controls**

- [x] The same mouse distance turns the ship by the same angle, within 1%, at 60 and 240 frames per second, and whether it takes 0.2 s or 1 s to turn 90°.
- [x] The ship stops turning within two ticks of the last mouse motion.
- [x] Mouse sensitivity can be set separately for pitch and yaw, and mouse pitch can be inverted.
- [x] Forward, strafe, slide, roll and one more key held together all reach `sim`.
- [x] The game captures the mouse and hides the cursor when its window gains focus, and gives both back when it loses focus.
- [x] When the window loses focus with keys held, the ship glides to a stop as if they had been released.

**Level**

- [x] One test level forms a loop: small room (16 m), straight tunnel (8 m wide), medium arena (36 m) with columns, curved tunnel (12 m wide), large arena (56 m) with one big object, vertical shaft (10 m wide), tall room (24 m), tunnel with a sharp 90° corner (10 m wide), and back to the small room.
- [x] These sizes are set in one place, and changing one still gives a closed level.
- [x] A test flies the whole loop with scripted input.
- [x] A screenshot from inside each cell shows no hole (the clear colour is magenta).

**Collision**

- [x] On hitting a wall, the ship keeps its speed along the wall and gets back 20% of its speed into the wall, so a head-on hit bounces a little and a glancing one slides.
- [x] Holding thrust straight into a wall, the ship comes to rest against it: after 1 s it moves less than 1 mm per tick.
- [x] Holding thrust into a wall while strafing along it, the ship reaches at least 95% of full strafe speed.
- [x] Sliding along a flat wall made of several faces, or flying through a portal, gives the same path as with one face or no portal, within 1 mm.
- [x] A ship whose centre is inside a doorway but whose hull clips the edge is pushed into the opening and gets through. A column's edge pushes it aside in the same way.
- [x] A collision never turns the ship.
- [x] 10,000 random flights at up to twice the highest speed never leave the level.
- [x] Pushed for 5 s into a corner where two walls meet at 30°, the ship stays inside, never exceeds its top speed, and comes to rest.

**Smooth motion**

- [x] At constant speed, the distance the camera moves each frame matches the time that passed, within 1 mm, at 25, 60, 144 and uneven frames per second. The same holds for a constant turn, within 0.01°.

**Crosshair**

- [x] A crosshair marks where the nose points. A second marker, switched on and off with a key, shows the direction of travel: a circle around the point the ship is flying to, or an arrow at the edge of the screen when that point is out of view. While the ship moves there is always one of the two, and it fades out as the ship stops.

**Cell view** (added while M1 was under way, because Ludo wanted to see what a cell is)

- [x] A key shows how the level is cut into cells: the walls take the colour of their cell, no two cells joined by a portal share a colour, and every portal has a bright frame. The screen names the cell the ship is in, with its number of walls and portals.

**Tuning**

- [x] Top speed, drag and mouse sensitivity can be changed while flying, and a key restores the defaults.
- [x] Their current values are visible on screen, with the ship's speed and the last measured glide.
- [x] The values Ludo settles on are the defaults when M1 closes.

**Ludo judges**, with the velocity marker off, so that he goes by feel and not by the instrument

- [x] The ship feels like a heavy hovercraft on wet ice with massive, instantaneous thrusters: not a spaceship in a vacuum, and not a person running on a floor. The glide is what tells you it has mass.
- [x] Pressing right while flying left at full speed feels crisp and elastic, like bouncing off an invisible bungee cord.
- [x] Tapping strafe feels quick enough to dodge a shot.
- [x] Walls feel solid, and scraping along one does not spoil your aim.
- [x] Flying past close walls shows no jitter.
- [x] He has flown every tunnel and room, and written down here which sizes, bends and obstacles feel right. They become the design rules for M4.

What he found on 2026-12-28, flying alone at 29 m/s. The sizes are the clear space between walls and obstacles; the ship is 2 m wide.

| Place | Clear space | Ludo's judgement |
| --- | --- | --- |
| Straight tunnel | 8 m | Right. Full speed, and room to turn around with a small strafe and glide. In the throwaway's narrower tunnel he could only turn on the spot |
| Curved tunnel, radius 30 m | 12 m | Right. Almost full speed while strafing through the bend |
| Tunnel with the 90° corner | 10 m | Right. The corner can be flown at full speed |
| Large arena with the cube (blue) | 56 m, 20 m beside the cube | Right. Room to manoeuvre, escape, and hide behind the cube |
| Shaft between the blue and the red room | 10 m | Right for this level. It is so short a passage that the two rooms feel almost like one |
| Medium arena with columns (green) | 36 m, 8 m beside a column | Right. He can loop around the columns at almost full speed. First it was 32 m with 4.5 m beside a column, and he could not fly around one without hitting it or the wall |
| Tall room (red) | 24 m | A bit tight: a connecting room, not one to stay in. Bigger and with something to hide behind, it would be a good place for a trap |
| Small room (violet) | 16 m | Too small to be more than a connection between tunnels |

## Lab: netcode on a line

Ludo has not written netcode before. This small program exists so he can judge M2. Two dots move on a line: one is his, one is remote. It lives in `lab/netcode/`, and no game code depends on it.

It is built in four pieces, each one something to run: (1) two dots, the server's view and the sliders, (2) prediction, (3) reconciliation, (4) interpolation. Ludo writes the reconciliation and interpolation functions himself, against failing tests.

- [x] Sliders for latency, jitter and packet loss.
- [x] Separate switches for prediction, reconciliation and interpolation.
- [x] It draws where the server thinks each dot is, next to where the client draws it.
- [x] **Ludo judges:** he can say what each switch fixes, and predict what breaks before turning it off.

## M2: Two ships

M2 proves that a second ship moves, looks and collides right over a network, and is the right size.

Ludo drafted these checks (commit `a0a3b69`) and agreed the cuts and additions with Claude on 2026-12-30, who rewrote the list. The level stays as it was in M1, apart from where players start, so that anything that feels different comes from the network.

"The bad link" is 100 ms round trip, 20 ms jitter and 5% loss. *Open* marks what must be settled before M2 starts. The size, the bump, what a bump looks like and the size of a correction come from a throwaway without a network (branch `try-ships`, not to be merged), which Ludo flew before M2 started.

It is built in five pieces, each one something to run:

1. **The connection:** the server as its own program, UDP, joining, leaving and timing out.
2. **The other ship, without hiding any lag:** its size, its look and the bump, and a client that flies the lap by itself.
3. **The own ship:** the input buffer, prediction, reconciliation and hiding corrections.
4. **The other ship under lag:** interpolated from afar, extrapolated near the player.
5. **The tools that are still missing:** the debug panel and recording a flight.

Ludo writes one function himself, against failing tests: the one in the server's input buffer that picks, each tick, which input to use for a player when some arrive late or not at all.

**Connection**

- [x] A dedicated server in WSL2 and two Windows clients run as separate processes and connect over UDP.
- [x] Two clients can join, and one can leave and join again while the other keeps flying. The ship of a player who quits disappears at once, and the others read a short line, such as "Player 2 left".
- [x] After 0.25 s without a packet from a player, the server lets go of their keys, so their ship glides to a stop. It stays in the game and can still be hit, so nobody escapes a fight by pulling the cable. If packets arrive again within 5 s, the player flies on.
- [x] After 5 s without a packet, the player times out: the ship disappears, and the others read "Player 2 lost connection". Whoever comes back later joins as a new player.
- [x] A client and a server built from different versions refuse to connect, and say why.
- [x] Every player starts at their own spot in the small room, in sight of the others, and never inside another ship.

**Own ship**

- [ ] It is predicted and reconciled: whatever the lag, it answers a key or the mouse in the same tick.
- [ ] On the bad link, 95% of its corrections move it at most 0.5 m, and none more than 0.75 m, also while turning and changing keys. Steady straight flight is the easy case, because there the server guesses a missing input right. Ludo noticed 1 of 10 pushes of 0.5 m, and 4 of 10 of 0.75 m. One missed input stays below that: up to 0.3 m after 100 ms, 0.5 m at a wall. Three in a row do not: about 1 m, 1.4 m at a wall.
- [ ] On the bad link, no correction turns it by more than 5°, also during fast mouse flicks. Ludo flicked to a target and tried to stop on it: with the turn hidden over 0.1 s he noticed 0 of 11 at 5°, 1 of 11 at 3° and 0 of 12 at 1°. Shown at once, he noticed 7 of 11 at 5°, so the hiding is what makes it work. One missed input in a fast flick is about 5°. Larger turns were not tried.
- [ ] The same holds while it scrapes a wall or clips an edge. The picture takes 0.1 s to follow a correction, and that never moves the camera into a wall.
- [ ] From the same start and with the same inputs, a minute of flight on Windows and on Linux ends within 1 mm.

**The other ship**

- [ ] From afar it is interpolated: on the bad link its position and orientation change evenly from tick to tick, without stalls or jumps. At a steady speed, no tick moves or turns it more than 10% too far or too little. While it changes direction, it is drawn at most 0.1 m off the path it really flew. The lab's interpolation, measured over an hour on the bad link, never stalled and stayed within 7% and 0.05 m. That has a price, and it is not a bug: with a delay of 100 ms, as in the lab, a ship at full speed is drawn about 4 m behind where the server has it.
- [ ] Near the player it is extrapolated instead: as it comes closer than 15 m, it moves over to where it should be by now. It does so evenly, without a jump, and from afar it is still interpolated, because fights happen at a distance and aiming needs an even picture.
- [x] Every ship collides as a sphere 3 m across, where M1 had 2 m, and the M1 checks still pass at that size.
- [x] It is drawn at most 0.5 m beyond that sphere, so 4 m from wingtip to wingtip, and shows where its nose and its top are. What sticks out is only drawn: it can dip into a wall or another ship. There is one stand-in ship, a rough fighter, not several designs.
- [x] Two ships that touch push each other apart, instead of overlapping or passing through. With a wall behind one of them, neither gets stuck or leaves the level. They part at 65% of the speed at which they met, within 5%, so a ship that hits a resting one head-on keeps about a sixth of its speed and the other takes the rest.
- [ ] Ramming is an option, not the main way to play, but it must be believable: on the bad link, two ships that bump are drawn at most 1.3 m apart or inside each other. Ludo let a ship charge at him. Interpolated, at the 0.2 s that he would see it late, he was thrown back by a ship still 5 m away: "it feels I have a large shield around me". With 0.05 s, about 1.3 m, it was still fair, and extrapolated it was believable. That was without jitter and loss.

**Tools**

- [ ] A debug panel shows round trip, loss, and size of corrections, and can add fake lag live. It has the same three switches as the lab.
- [x] A client can fly the lap by itself. With two windows on one computer, the one without focus lets go of its controls, so the other ship would never move.
- [ ] A client can record a flight: its inputs and the snapshots it received. Replaying the recording without a window gives the same corrections.

**Ludo judges**

- [ ] Flying at 100 ms feels the same as offline.
- [x] He has flown every tunnel and room with a second ship, and written down here which ones feel too tight or too empty. That decides the sizes for M3. On 2027-01-01, on one computer against the ship that flies the lap, the bump felt OK, and so did the 3 m size in tunnels and rooms. No size changes for now.
- [ ] *Optional: M2 can be finished without it, and it then moves to M3.* He has flown for 15 minutes against another person, each on their own computer, and written down here how the bumps and the sizes felt. Until then only pilots that never dodge at the last moment have flown the other ship.

## M3: Combat

- [ ] One primary weapon and one homing missile.
- [ ] Shields, death, respawn, score.
- [ ] Firing feels instant on the shooter's screen; the server decides hits.
- [ ] Hit, damage and death have clear visual and sound feedback.
- [ ] **Ludo judges:** with two ships, every tunnel and room still has room to pass, dodge and circle. M1 only judged the sizes alone.
- [ ] **Ludo judges:** in a fight, sliding up and down and rolling are worth using. In M1, alone in the level, he had no reason to.

## M4: A game

Starts with a decision: co-op against AI enemies, or player-versus-player deathmatch. Make it after playing M3, record it in `docs/DECISIONS.md`, then write the checks, starting from the ones for M4 under "Parked checks". Either way:

- [ ] A session runs from joining to a result screen.
- [ ] One level is designed for playing, not for testing.
- [ ] With objects in place, every passage keeps the clear space that M1 and M3 found right.
- [ ] Two machines play a full session over a real network.
- [ ] **Ludo judges:** someone else asks to play again.

## Parked checks

Cut from M1 on 2026-12-28, in Ludo's wording apart from small trims. Read the matching group before writing a milestone's checks. The full first draft is in commit `317fc6b`. The points for a second ship moved to M2 on 2026-12-30.

**For M4, when a level is designed for playing**

- Corridors are comfortably wider than the ship's collision diameter (maybe 3x or 4x), so players can strafe and dodge incoming fire without constantly scraping both walls. *Replace with the sizes found in M1.*
- Levels use vertical shafts, spiral ramps and stacked rooms, never feeling like a flat 2D floor plan extruded upward.
- Tight, high-speed tunnels regularly open into larger multi-tiered rooms (arenas) that give players room to circle-strafe, trichord and read enemy positions.
- Dead-end nooks, sharp acute corners and overhanging struts are wide enough that the ship can always turn around or back out cleanly.
- Distinct colour palettes, lighting temperatures or unique geometric props differentiate major zones, so players know where they are even when flying upside down. *On 2027-01-01, chasing the second ship, Ludo lost track of his own orientation a couple of times, mostly in large rooms. He could always tell where the other ship was facing. Fine for now; he wants to look at it again after M3.*
- Junctions, where a player can choose between ways. The test level is a single loop, so everyone knows where the other ship will come out. (Cut from M2, with vents and intersections. It may be wanted in M3.)

**Controls and settings, no milestone yet**

- Players can seamlessly combine keyboard and mouse, dual-stick gamepad, or HOTAS/joystick without one device locking out the others.
- Invert Y is set for mouse and gamepad independently.
- At least two inputs can be bound per action (e.g. Q/E and mouse wheel or extra mouse buttons for roll).
- Binding an already-used key either warns the player or cleanly swaps/unbinds the previous action, instead of silently triggering both.

**Doors, no milestone yet.** They need a decision first: today a level never changes while playing.

- Sliding doors never crush or trap the ship; either the door pushes the ship gently out of the threshold, or it reverses/pauses when obstructed.
- Getting pinned between a closing door and a floor resolves cleanly.

**Ideas, not checks yet**

- **Ship customization:** enhancements or boosters that change flight values. Ludo flew with higher top speed, drag and mouse values, and there is room above the defaults. Glide is top speed divided by drag, so a faster ship also slides further. Each ship would then need its own flight values, known to both server and client, or prediction goes wrong. Mouse sensitivity is a player's preference on the client, so a faster-turning ship would need something else.
- **Boost:** hold a key to fly faster. Tried on branch `try-boost`. Dropped from M1, since the ship itself is now fast enough; it could return as a customization.
- **Auto-level to the nearest wall:** level to the closest wall of the cell the ship is in, not to the world's up. In a tunnel that runs straight up, the world's up says nothing about roll: a small move of the nose turns "level" upside down, and the ship rolls by itself. Ludo lost his orientation there with auto-level on.

**Not kept as checks**

- How it is built, not what it does: exponential damping, multiplying the turn on the right of the orientation, renormalizing the quaternion.
- Always true for a sphere: rolling beside a wall without a wing snagging.

## Not in this version

Accounts, matchmaking, NAT traversal, a level editor, a campaign, anti-cheat beyond server authority. Internet play means a server with a reachable address.
