---
name: commit
description: When and how to commit in this repository. Use whenever a change reaches a commit point during any work here (a complete change with passing tests, a finished tidy-up, a changed decision, or just before something risky), and whenever asked to commit, branch or merge.
---

# Commits and branches

Commit at the points below without asking. The user reviews each step and approves every merge into `main`.

## When to commit

- One complete change works and its tests pass.
- A tidy-up that changes no behavior is done. Keep it apart from new behavior.
- A decision changed in `docs/`, when no code changed with it.
- Something risky is next, and the current state works.

Don't commit failing tests, half-done work, throwaway tests, or two unrelated changes together. If the message needs "and", it is probably two commits.

A commit is one change, not one file. Tests, docs, migrations and generated files that belong to the change go in the same commit, so every commit builds.

## How to commit

1. Read `git status` and the full diff. Write from the diff, not from memory.
2. Choose the files for one change and add them by name. Never `git add .` or `-A`.
3. Leave out anything the user changed that isn't part of this work, and tell them.
4. Reread `git diff --staged`. Check every claim in the message against it.
5. Commit. If the check refuses, fix the message or the staged files. Never use `--no-verify`.

## Message

```
storage: refuse edits to the attempt log

Mastery is recalculated from this log, so a changed entry would
silently change what counts as learned.

- src/storage/schema.sql: triggers that reject update and delete
- src/storage/tests/log_test.cpp: tries both and expects a refusal

Tested: storage tests
```

- **First line:** `area: what changed`, at most 72 characters. The area is a system from `docs/architecture.md`, or `helper`, `build`, `docs` or `claude`.
- **Reason:** why the change was needed, when the first line doesn't make it obvious.
- **Files:** with more than one file, one line each: `- path: what changed there`. Say what is specific to that file; don't repeat the first line. Generated files share one line, `- helper/records/: ...`.
- **Tested:** only what was actually run and passed. Leave it out otherwise.

`.githooks/commit-msg` checks the first line and the file lines. It can't tell whether a line is true. It must be turned on once in each clone:

```bash
git config core.hooksPath .githooks
```

## Branches

| Branch | Starts from | Merges into | When |
|---|---|---|---|
| `stage-N`, such as `stage-2` | `main` | `main` | "Done when" is met and **the user approves** |
| `stage-N-part`, such as `stage-6-checker` | `stage-N` | `stage-N` | The part's steps are reviewed and its tests pass |
| A short name for other work | `main` | `main` | The user approves |

- Only stages 4 and 6 use part branches. Start each part after the previous one has merged.
- Don't use a slash, as in `stage-6/checker`. Git refuses it while `stage-6` exists.
- Never commit directly to `main`. If on it, make the branch first.
- Merge with `git merge --no-ff`. After a stage merges, tag `main`: `git tag -a stage-N-done -m "<stage name>"`.
- Fix problems with a new commit, or `git revert`. Don't rewrite commits the user has already reviewed.
- Never push, force, or delete an unmerged branch unless the user asks.
