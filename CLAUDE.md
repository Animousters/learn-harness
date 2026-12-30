# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

You are developing the app described here, not acting as its tutor. "Tutor", "checker" and "learner" below are parts of the running app. Runtime prompts belong in the app's own files, never in this one.

## Status

Stage 1 is under way: the build is set up, `types` is the only system so far, and the Python helper holds only its generated records and their JSON converter. Work follows the stages in `docs/build-plan.md`. Do not scaffold or write app code for a stage until the user says to start it. Claude writes small, tested, explained steps; the user approves each before the next. Claude commits on the stage's branch without asking, at the points in the `commit` skill; only the user approves a merge into `main`.

Read `docs/architecture.md` before designing or writing code. It holds the systems, what each may use, flows, learning rules, libraries, reasons, and what is still open or unproven. Keep it current when a decision changes.

## Commands

```bash
cmake --preset dev                      # configure, once
cmake --build --preset dev              # build
ctest --preset dev                      # all tests
ctest --preset dev -R boundaries        # tests whose name matches
cmake --build --preset dev --target python_records   # after changing a C++ record
cmake --preset lint && cmake --build --preset lint && ctest --preset lint   # Clang and clang-tidy
clang-format --dry-run --Werror $(git ls-files '*.cpp' '*.hpp')             # formatting
```

The tests cover the Python helper too: `pytest`, `pyright`, `ruff`, and whether `helper/records/` matches the C++ records. They need `uv`.

Add a system with `add_system` from `cmake/add_system.cmake`. It keeps a system's links hidden from the systems that use it. Add its tests with `add_system_test`.

## Product

An app that takes any material on any topic, organizes it into a course, and tutors one learner to real command of it faster than working every problem by hand. Optimize for learning per hour: the fewest problems that produce and prove the skill.

- "Problem" means any task that shows command of the subject: calculation, proof, essay, program, explanation.
- First test course: linear algebra from MIT 18.06SC. Code must not assume MIT, math, or a course format.
- Prior art: [LearnHarness](https://github.com/amosblomqvist/learnharness), which the user uses and likes. Parity is not a goal. It is AGPL-3.0: copying its code or prompts brings that license.

## Architecture

Code decides what happens next; models teach and judge.

C++20 app with Qt 6 Widgets, plus one Python helper process that does exact math, reads files and runs untrusted code. C++ decides, Python computes: the helper never calls a model, opens a database or picks the next step.

- One CMake library per system, linked only to the systems it may use. Do not add a link that `docs/architecture.md` does not list without asking.
- Records are defined once, in C++ (`types`). The Python versions are generated; never edit them.
- Use Qt or Python built-ins before adding a library. Ask before adding one, and record why.

Components:

- **Course builder:** materials in, course map out. Only it and the helper's file readers know about source formats.
- **Course map:** topics, prerequisites, order, assessments, and the source passages behind each topic. The user can correct it.
- **Learner record:** append-only log of attempts, reasoning in the learner's own words, hints, misses and time. Mastery and review dates are computed from it, never stored as model opinion.
- **Planner:** course map + learner record + current time in, next step out. No model calls. Every decision carries its reason, and the user can override it.
- **Context builder:** assembles each model call from records.
- **Tutor:** model that probes, teaches, hints and discusses within the step it is given. Cannot choose the next step or mark anything learned.
- **Checker:** verifies content and grades attempts, separately from the tutor. Its methods plug in per subject. Reports which topics an attempt showed or missed, and how certain it is.
- **Solution store:** only the checker can read a solution before an attempt is submitted.
- **Author:** writes problems, solutions and worked examples. Never reads solutions back.
- **Session:** runs the learning loop between the other systems. Decides nothing itself.
- **Exams:** assembles, times and submits exams. Has no access to the tutor.

The planner and context builder are deterministic: same inputs, same output. Keep them testable without a model.

## Required behavior

- **Course building:** every topic traces to its source. Surface gaps, weak sources and conflicts; do not silently fill or choose. Mark content that comes from outside the supplied materials. Keep their terminology and notation.
- **Verification:** explanations, problems, solutions and grades get a check independent of the model that produced them. Unverifiable content is labeled as such.
- **Teaching:** probe before teaching and skip what the learner can already do. One reasoning step at a time: predict, teach, check, repair. Then worked example, partly worked, unaided.
- **Practice:** one active problem, solution committed before it is posed, smallest hint that unblocks.
- **Mastery:** only unaided work on unseen problems counts, including after a delay. Being taught, confidence, self-ratings and assisted solves do not.
- **Review:** full problems return as new variants across days and weeks.
- **Exams:** timed, no AI help. They gate units, and failures map to topics. Use supplied exams if present; otherwise generate them.
- **Long-form work:** accept derivations, proofs and essays, and give feedback on them.
- **Measurement:** record enough to tell whether delayed unaided performance and time spent are improving.

## Context and tokens

- Each model call has a fixed token budget and is built fresh from records. No growing transcript, and no model-written summary standing in for one.
- Contents: fixed rules, current topic and step, relevant learner record, source passages for that step, last few exchanges.
- Over budget: drop by a fixed priority order and log what was dropped.
- Save state as it happens, as validated records.
- Never send whole source files, or leave background output in later calls.
- Do not use a model where code will do.
- Log tokens per call and per topic learned. Baseline to beat, from the user's LearnHarness sessions: 93k prompt tokens per call on average, 78 prompt tokens per output token.

## Open

Ask the user before settling anything under "Proposed, not yet decided" or "Open" in `docs/architecture.md`.

## Boundaries

- Targets: Linux (the user's Arch desktop) and macOS. Do not block Windows, but it is not tested.
- No web, Electron or terminal interface, and no browser engine.
- The app is MIT-licensed. Do not add GPL or AGPL libraries; LGPL is fine when linked as a separate library file.
- Course materials stay outside this repository (the user's are in `~/school/`); reference by path, never commit.
- Nothing from `~/brain` goes in this repository.
- `~/.config/LearnHarness` belongs to the installed app and holds credentials; never write to it.
