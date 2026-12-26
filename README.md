# Dead Reckoning

A 6DoF multiplayer first-person shooter. The name is a codename: finding your position from speed and heading alone, with no landmarks.

## Start

1. Install: Git, CMake, Ninja, LLVM/clang, the Visual Studio Build Tools (for the Windows SDK), and WSL2 with clang, CMake and Ninja inside it.
2. Read `docs/DECISIONS.md` and change anything you disagree with. This is the cheapest moment to do it.
3. Run `git init`, then commit these files.
4. Open the folder in Claude Code, in the terminal or the Desktop app, and send:

> Read CLAUDE.md and everything in docs/. Before writing code, tell me in ten lines or fewer what you find unclear or wrong in the plan. Once I answer, build M0 through to its definition of done.

## Before each milestone

1. Write or rewrite its acceptance checks in `docs/ROADMAP.md`, then ask Claude to challenge them.
2. Write your predictions in `docs/JOURNAL.md`.
3. Send: "Start M1" (or the next one).

## After each milestone

1. Play the build. Judge the "Ludo judges" items.
2. Read the brief in `docs/JOURNAL.md` and the files it lists.
3. Run `/tour` and answer before you look.
4. Make the "Try it by hand" change yourself.
5. Do the 20-minute retrospective in `docs/JOURNAL.md` and change one thing in the harness.
