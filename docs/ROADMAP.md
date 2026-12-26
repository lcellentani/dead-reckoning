# Roadmap

**Current milestone: M0**

Each milestone ends with something Ludo can run. The checks for M2 and M3 are drafts for him to rewrite when he gets there. Networking comes second because it shapes everything after it.

## M0: Walking skeleton

One thin line through every module.

- [ ] A window shows one lit room, and a free camera moves in it.
- [ ] `sim::step` runs at a fixed 60 Hz, separate from the frame rate.
- [ ] Client and server run in one process and exchange real messages through the fake link.
- [ ] One command builds everything on Windows; one builds the server and tests on Linux.
- [ ] Headless tests run with one command on both systems, and under sanitizers on Linux.
- [ ] One command runs the client on scripted input and saves a screenshot.
- [ ] The dependency rule is enforced by CMake targets.

## M1: Flight

A ship flies through a small tunnel level with full six degrees of freedom.

**Ludo writes these checks before M1 starts. Claude challenges them, but does not write them.** A good check can be answered yes or no by someone who was not in the conversation. Cover:

- [ ] Movement: 
- [ ] Controls: 
- [ ] Level: 
- [ ] Collision: 
- [ ] Tuning: 
- [ ] What only Ludo can judge: 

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
