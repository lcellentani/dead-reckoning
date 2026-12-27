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
