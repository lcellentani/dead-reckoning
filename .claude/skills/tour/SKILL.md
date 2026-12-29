---
name: tour
description: Walk Ludo through part of this codebase so he can navigate it himself. Use when he asks for a tour, asks how something in the project works, or wants to test his own understanding of it. Also use it yourself, without being asked, when a piece of work lands: a new behaviour is committed and its tests pass.
argument-hint: "[feature, module or question]"
---

# Tour

Topic: $ARGUMENTS

When a piece of work has just landed, start with "Find this" below. Otherwise go straight to "Walk a path".

## Find this

About 10 minutes, after each piece of work and not saved up for the end of the milestone. Skip it for fixes and refactorings that add no behaviour.

1. **Ask three questions about behaviour**, such as: "Where is it decided that the velocity marker fades?" At least two are about the new work; one may be about older code it touches. Find each answer in the code yourself first. Never name the file or module, or hint at it.

2. **Ludo says where he looked first**, and where he found it. Wait for his answers.

3. **Treat a wrong first guess as a defect in the code or the map.** Say what misled him, and once the exercise is over, fix it: the name, the file, or "Where do I find...?" in `docs/ARCHITECTURE.md`. If his guess is the better home for the code, say so.

4. **Ludo picks one of the three to follow in depth.** Walk that path as below. The rest he only needs to be able to find.

## Walk a path

If there is no topic, use the newest milestone brief in `docs/JOURNAL.md`. Read the code before you speak; never answer from the docs alone. Change no code during a tour.

1. **Ask for a prediction first.** One question, such as: "A shot hits a ship. Which modules does that pass through, and who decides the damage?" Wait for his answer. If he says to skip it, go on.

2. **Follow one real path through the code**, from trigger to effect, in at most seven stops. For each stop: `path:line`, what happens, and why it is there and not elsewhere. One or two lines each.

3. **Compare with his prediction.** Say what he had right and where the code differs. If his version is better than the code, say so and offer to record it as a change.

4. **End with one question he can only answer by opening a file.** Name the question, not the file.

If the code was hard to follow at any stop, that is a defect in the code, not in the reader. Name it and offer to fix it.
