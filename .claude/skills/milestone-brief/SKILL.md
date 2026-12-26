---
name: milestone-brief
description: Close a finished milestone. Checks the docs against the code and writes a one-page brief so Ludo can take ownership of what was built. Use when all acceptance checks of the current milestone pass.
---

# Milestone brief

1. Run every acceptance check of the current milestone in `docs/ROADMAP.md`. If one fails, stop and fix it. Tick only what you saw pass; leave the "Ludo judges" items for him.

2. Compare `docs/ARCHITECTURE.md` with the code: modules, dependency rule, tick flow, glossary. Open every path in "Where do I find...?" and confirm it answers the question. Fix what is wrong.

3. Add a brief at the top of "Milestone briefs" in `docs/JOURNAL.md`, one page at most:

   - **Run it:** the exact commands.
   - **What exists now:** three to five lines.
   - **Read these, in this order:** at most five places, as `path:line`, one line each on what to notice. Choose the code that carries the design, not the biggest files.
   - **Decisions:** the entries added to `docs/DECISIONS.md`, one line each.
   - **Weak spots:** what is hacky, fragile, untested or likely to change. Be blunt.
   - **Try it by hand:** one small change Ludo can make in 15 to 30 minutes that touches the most important new code. Say what he should see when it works. Do not give the solution.

4. Look at the interventions logged during this milestone. For each one with an empty "Harness change", propose one guide or sensor in a single line. Do not write the retrospective; that is Ludo's.

5. Commit, reply with the brief's "Run it" and "Weak spots", plus your harness proposals, and stop.
