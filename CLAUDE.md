# Dead Reckoning

A 6DoF first-person shooter with multiplayer, in the tradition of Descent and Forsaken. All names, levels and art are original.

Goals:

1. Ludo gets better at directing AI agents. This is the main goal; the game is where he practises.
2. A playable multiplayer game.
3. Ludo can open any file at any time, understand it, and find his way around as if he had written it.

Goal 3 is a build requirement. A feature that works but that he cannot follow is not done.

## Read first

- `docs/ARCHITECTURE.md`: the map. Modules, dependency rule, data flow, where to find things.
- `docs/ROADMAP.md`: the current milestone and its acceptance checks.
- `docs/DECISIONS.md`: why things are the way they are.

## How we work

You own the path; Ludo owns the destination. Within a milestone, design, write, test, fix and commit without asking for approval of plans, diffs or steps.

Stop and ask only for a one-way door:

- changing the module dependency rule or who owns game state
- adding a third-party dependency not listed in `docs/DECISIONS.md`
- cutting or adding something in the milestone's scope

For every other choice, pick one, move on, and record it in `docs/DECISIONS.md` if a reader would later ask "why is it like this?".

Before a new feature or check goes into a milestone, however small, say whether it needs a throwaway version first. It does when a check depends on how something feels or looks, and nobody can write down the numbers or the behaviour yet. A throwaway lives on its own branch, is never merged, and ends in checks that say what Ludo wants.

Before Ludo flies a throwaway, run it on input shaped like his, and check that it shows what the question is about.

When a piece of work teaches something new to Ludo, such as netcode, he writes its core function:

1. Say which function you leave to him before you build the piece. Prepare everything around it, and a test that fails until it works.
2. Give hints before any solution, then review what he wrote.
3. Ask him to explain it in his own words. Confirm what is right, and correct the exact part that is off.
4. When the piece lands, run "Find this" from the `tour` skill.

## The harness

The harness is everything that keeps your work right without Ludo watching. Guides steer you beforehand: this file, `docs/`, the skills. Sensors tell you afterwards: tests, build rules, screenshots, debug output.

When Ludo steps in, or you find a mistake of a kind that could happen again:

1. Fix it.
2. Propose the one guide or sensor that would have prevented it. Prefer a sensor, because a check that fails beats a rule that can be forgotten.
3. Add it once Ludo agrees, and fill in the "Harness change" column in `docs/JOURNAL.md`.

Keep the harness small. Remove a rule when a sensor replaces it. Do not build tooling the current milestone does not need.

## Definition of done for a milestone

1. Every acceptance check in the roadmap passes, and you ran it yourself.
2. Tests pass, including the network tests under simulated latency and packet loss.
3. `docs/ARCHITECTURE.md` matches the code. Update it in the same commit as the code that changes it.
4. You ran the `milestone-brief` skill.

Then stop. Do not start the next milestone until Ludo says so.

## Code Ludo can read cold

Ludo is a very experienced C++ engine programmer. Do not explain C++; explain this codebase. Two areas need more care:

- **Netcode is new to him.** Comment the reason behind each technique, and name it so he can look it up.
- **Rendering: he knows the core concepts but is not a specialist.** Prefer the plain technique over the clever one, and say why a pass exists.

Rules for all code:

- The C++ namespace is `dr`, with one nested namespace per module: `dr::sim`, `dr::net`.
- Prefer plain structs and free functions. Use a class only to protect an invariant or own a resource.
- Data flow is visible at the call site: pass inputs in, return outputs. A function that returns a result does not also change its arguments. If it has two results, it returns both in a named struct. The exception is a function whose name says what it changes, such as `add_player` or `read_u8`. No globals, singletons or hidden registration.
- One concept per file, named after the concept. Someone guessing the filename should guess right.
- One name per concept everywhere: code, docs, logs, UI. The glossary is in `docs/ARCHITECTURE.md`.
- No abstraction before its second real use. No template metaprogramming.
- Each module's main header opens with a short comment: what it owns, what it does not, and where to start reading.
- Comments give reasons, units, coordinate spaces and invariants. Never narrate the code.
- Remove dead code and unused options in the commit that makes them unused.

## Verify your own work

Ludo will not catch your mistakes in a diff, so build the means to catch them yourself:

- `sim`, `net` and `server` run headless, with no window or GPU, on Windows and on Linux (WSL2).
- Warnings are errors. On Linux, tests also run under address, undefined-behaviour and thread sanitizers.
- Network tests run a server and clients in one process over a fake link with configurable latency, jitter and loss.
- The client can run a scripted input for N frames, save a screenshot and exit. Look at the screenshot after rendering changes, and run the `windows-debug` preset, which fails on any Direct3D warning.
- For anything new on screen that moves, look at a series of frames from a scripted flight, not one picture.
- When you fix a bug, first write the test that reproduces it.

How the flight feels cannot be tested. Say when something needs Ludo's hands on the controls.

## Commits

Small, each one builds and passes tests. The subject says what changed; the body says why. The history should read as the story of how the game was built. Never push.

## Talking to Ludo

Lead with the result. Keep it short, no long prose. Reference code as `path:line`. Say plainly what is broken, faked or untested.
