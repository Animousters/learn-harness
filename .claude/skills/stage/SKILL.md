---
name: stage
description: Start, continue or close a build stage from docs/build-plan.md, one reviewed step at a time.
argument-hint: "[stage number] [close]"
disable-model-invocation: true
---

# Build stage

Request: `$ARGUMENTS`

- A number: start that stage, or continue it if it is already current. The user typing this is their go-ahead for that stage only.
- `close`: check the current stage and close it.
- Nothing: continue the current stage. If none has started, say which is next and stop.

Read `docs/build-plan.md` and the parts of `docs/architecture.md` this stage touches. They are the source of truth; if this file disagrees with them, follow them and say so.

## Start

1. Check that every earlier stage is closed. If one isn't, say what is unfinished and ask before going on.
2. Check "Needed from the user" for this stage. Ask for anything missing that blocks the first step.
3. Find what this stage must settle in `docs/architecture.md`: items under "Proposed, not yet decided" and "Open". Ask about each, with pros and cons and a recommendation. Don't fill a gap silently.
4. If an item under "Unproven" belongs to this stage, test it first, in throwaway code. If it fails, stop and discuss it before building on it.
5. List the stage's steps, small enough to review one at a time. Wait for approval of the list.
6. Run `git config core.hooksPath .githooks` if this clone doesn't have it set. Make the branch `stage-N` from `main`, following the `commit` skill.
7. Set "Current stage" in `docs/build-plan.md`.

## Each step

1. Say what the step does and why.
2. Write it with its tests. Stay inside this stage and this step.
3. Run the tests. Report failures with their output.
4. Commit each finished, tested change, following the `commit` skill. No approval is needed.
5. Explain the code: what each new part does, why it is built that way, and anything that deserves a close look.
6. Stop and wait. Don't start the next step without the user's approval. Fixes from the review become new commits.

Ask before adding a library or a link between systems that `docs/architecture.md` doesn't list. When a decision changes, update that file in the same step.

## Close

1. Run the stage's "Done when" checks and show the evidence: commands, output, and what the user can try. A check that can't run here, such as a Mac build, stays open until the user confirms it.
2. If anything is unmet, say so and leave the stage open.
3. Move what the stage settled or proved out of "Proposed", "Open" and "Unproven" in `docs/architecture.md`.
4. Mark the stage closed in `docs/build-plan.md` and commit.
5. Ask the user to approve the merge into `main`. Then merge and tag it, following the `commit` skill. Name the next stage, but don't start it.
