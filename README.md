# Dead Reckoning

A 6DoF multiplayer first-person shooter. The name is a codename: finding your position from speed and heading alone, with no landmarks.

## Build and run

You need Git, CMake 3.28 or newer, Ninja and LLVM/clang. On Windows, also the Visual Studio Build Tools and the Windows SDK. Linux means WSL2 with `sudo apt install clang cmake ninja-build git`.

| To | Run |
| --- | --- |
| Build and test everything on Windows | `cmake --workflow --preset windows` |
| The same, with Direct3D checking the renderer. Do this after changing `render` | `cmake --workflow --preset windows-debug` |
| Build and test the headless parts on Linux | `cmake --workflow --preset linux` |
| The Linux build with sanitizers | `cmake --workflow --preset linux-asan`, then `linux-tsan` |
| Play | `build\windows\dead_reckoning.exe` |
| Start a server for playing over a network | `build\windows\dead_reckoning_server.exe`, or `build/linux/dead_reckoning_server` in WSL2. With `--local`, only players on this computer can join |
| Play on a server | `build\windows\dead_reckoning.exe --connect <address>`. For a server in WSL2, `wsl hostname -I` tells the address |
| Have another ship around | Add `--fly-lap` to a client: `build\windows\dead_reckoning.exe --connect localhost --fly-lap`. It flies the lap by itself |
| Play from another PC | Copy `build\windows\dead_reckoning.exe` there, again after every change to the game version. Run it with `--connect` and the address that `ipconfig` shows on the server's PC. Windows Firewall there must let the server through, on UDP port 47300 |
| Step through the game or a module's tests in Zed | `debugger: start` from the command palette, then pick an entry. They are in `.zed/debug.json` |
| Look for holes in the level (also one of the tests) | `build\windows\dead_reckoning.exe --check-holes` |
| Play with the netcode lab | `build\windows\netcode_lab.exe` |
| Fly a fixed script and save a picture | `build\windows\dead_reckoning.exe --screenshot shot.png` |

The first build downloads the libraries and takes longer.

**Controls:** W A S D to move, Space and Left Ctrl for up and down, mouse or arrow keys to turn, Q and E to roll, Esc to quit. The keys that tune the flight are listed on the screen.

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
