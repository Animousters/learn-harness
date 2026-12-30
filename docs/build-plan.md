# Build plan

Inside out: finish the parts everything else depends on first. Systems and flows are described in [architecture.md](architecture.md).

Current stage: 1, on branch `stage-1`. **A stage starts only when the user says so.**

| Stage | Builds | Done when |
|---|---|---|
| 1. Foundation | Project setup, `types`, generated Python records, one throwaway test of formula drawing | A record goes C++ → Python → C++ unchanged, a bad value is rejected, and formulas from real coursework draw clearly. Builds on Linux and on a Mac |
| 2. Storage | `storage`, `solutions` | Edits to the log are refused, and the attempts can be rebuilt from the text file after deleting a test database |
| 3. Decisions | `mastery`, `planner` | Simulated learners (steady, forgetful, returning after a break) get sensible steps, each with a reason. The same inputs always give the same output |
| 4. Helper | `helper_link`; then math and LaTeX, PDF, other readers, sandbox, in that order | A stuck calculation is stopped without harming the app. 30-50 answers the user would really type are read correctly or refused clearly |
| 5. Model access | `gateway`, `context` | Tokens per call are measured, calls stay under the limit, and dropped content is logged. Tests use recorded replies, so they need no model |
| 6. AI systems | `checker`, then `author`, `tutor`, `course_builder` | The checker matches known grades on labeled examples. No hint in the test set gives away an answer. A real unit imports into a map the user agrees with |
| 7. Coordination | `session`, `jobs`, `exams` | A scripted learner completes a topic and an exam with no window. The app resumes correctly after being killed midway |
| 8. Window | `window`, `app` | The user finishes a real 18.06SC unit in the app, from import to exam |
| 9. Sharing | Packaging, setup for others, API key route | It installs and runs on a machine without developer tools |

## How a stage runs

Claude writes, the user reviews.

1. The user says to start. Claude checks the libraries under "Watching" in `docs/architecture.md`, confirms any item under "Proposed, not yet decided" that the stage needs, lists the steps, then makes the stage's branch.
2. Claude writes one small step with tests, and explains what it does and why.
3. Claude commits each finished, tested change on the stage's branch without asking.
4. The user reviews and approves the step before the next one. Fixes become new commits.
5. The stage closes when its "Done when" is shown to the user, not just reported. The user then approves the merge into `main`.

Each stage has one branch, such as `stage-2`. Stages 4 and 6 also use a branch per part, such as `stage-6-checker`, merged into the stage's branch one after another. The `commit` skill has the full rules.

## Accepted trade-off

Nothing is usable until stage 8, so problems with how studying feels show up late. Two things soften that:

- Formula drawing is tested in stage 1, because it was a main reason to choose C++. It passed on Linux with MicroTeX; a Mac is still to be tested.
- Proposed: sketch the main screens on paper before stage 7.

## Needed from the user

| Before stage | What |
|---|---|
| 1 | Access to a Mac to build on |
| 4 | 30-50 answers as they would really be typed |
| 6 | The location of the 18.06SC files, and help grading the labeled examples |
