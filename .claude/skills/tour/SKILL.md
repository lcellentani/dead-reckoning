---
name: tour
description: Walk Ludo through part of this codebase so he can navigate it himself. Use when he asks for a tour, asks how something in the project works, or wants to test his own understanding of it.
argument-hint: "[feature, module or question]"
---

# Tour

Topic: $ARGUMENTS

If there is no topic, use the newest milestone brief in `docs/JOURNAL.md`. Read the code before you speak; never answer from the docs alone. Change no code during a tour.

1. **Ask for a prediction first.** One question, such as: "A shot hits a ship. Which modules does that pass through, and who decides the damage?" Wait for his answer. If he says to skip it, go on.

2. **Follow one real path through the code**, from trigger to effect, in at most seven stops. For each stop: `path:line`, what happens, and why it is there and not elsewhere. One or two lines each.

3. **Compare with his prediction.** Say what he had right and where the code differs. If his version is better than the code, say so and offer to record it as a change.

4. **End with one question he can only answer by opening a file.** Name the question, not the file.

If the code was hard to follow at any stop, that is a defect in the code, not in the reader. Name it and offer to fix it.
