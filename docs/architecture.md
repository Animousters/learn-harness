# Architecture

How the app is divided and what it is built with. Product requirements are in [CLAUDE.md](../CLAUDE.md); the order of work is in [build-plan.md](build-plan.md).

Status: stage 1 is under way. Library facts were checked on 2026-12-29. [Unproven](#unproven) lists what must be tested before relying on it.

## The language split

**C++ decides, Python computes.** The C++ app owns the window, every decision, every model call and all data. One Python helper process does exact math, reads files and runs untrusted code.

The helper never calls a model, opens a database or picks what happens next. It takes a request, returns a result, and can be stopped and restarted at any time.

```
CMakeLists.txt, CMakePresets.json
cmake/           add_system, which makes each system's library, and CPM.cmake
src/<system>/     one CMake library per system, with its own include folder and tests
helper/           Python project managed by uv, imported as `helper`, so that helper/math
                  doesn't hide Python's own math module
  readers/  math/  sandbox/
  records/        generated from the C++ records, never edited
tests/            checks on the build itself, such as forbidden links
docs/
```

## Systems

"May use" is the complete list. A system can't compile against one it isn't linked to, so a forbidden use fails the build. Every system may also use `types`.

| System | Owns | May use |
|---|---|---|
| `types` | Record definitions and the settings record. The only code that touches reflect-cpp | nothing |
| `storage` | Learner database, append-only log, migrations, attempt text file, backups | – |
| `solutions` | Solutions database | – |
| `mastery` | Log and time in; mastery and review dates out | – |
| `planner` | Next step and its reason; overrides | – |
| `context` | Builds each model call within its token limit; reports what was dropped | – |
| `gateway` | The only code that runs `claude` or calls an AI provider | – |
| `helper_link` | Starts, talks to, stops and restarts the Python helper | – |
| `tutor` | Probes, teaches, words hints, discusses | `context`, `gateway` |
| `author` | Writes problems, solutions and worked examples | `context`, `gateway` |
| `checker` | Verifies content, reads and grades answers, finds sticking points; subject plug-ins | `context`, `gateway`, `helper_link`, `solutions` |
| `course_builder` | Course map, corrections to it, import steps | `context`, `gateway`, `helper_link` |
| `jobs` | Queue for preparing problems and importing sources | `author`, `checker`, `course_builder`, `storage` |
| `exams` | Assembly, timing, submission | `planner`, `mastery`, `checker`, `storage` |
| `session` | The learning loop, step by step | `planner`, `mastery`, `tutor`, `checker`, `storage` |
| `window` | Display and input | `session`, `exams`, `jobs` |
| `app` | Starts everything and connects it | all |

```mermaid
flowchart TD
  subgraph CPP["C++ app"]
    window --> session & exams & jobs
    session --> planner & mastery & tutor & checker & storage
    exams --> planner & mastery & checker & storage
    jobs --> author & checker & course_builder & storage
    tutor & author & checker & course_builder --> context & gateway
    checker & course_builder --> helper_link
    checker --> solutions
  end
  helper_link -->|"JSON lines"| helper
  subgraph PY["Python helper"]
    helper --> readers & math & sandbox
  end
```

What the table guarantees:

- `planner`, `mastery` and `context` can't reach a model, clock, file, database or Qt. Time and data are passed in, so the same inputs give the same output and they can be tested without a model.
- `exams` can't use `tutor`, so "no AI help" doesn't depend on a setting.
- Only `checker` can open solutions. `author` hands them over and can't read them back; `tutor` never can.
- `session` passes things between systems and decides nothing itself.
- Only `window` uses Qt's widgets and drawing. It also holds MicroTeX, behind one class, so the formula library can be replaced without touching anything else. `storage` and `solutions` use Qt SQL. `gateway` and `helper_link` use Qt only to run programs.

## Flows

### The learning loop

```mermaid
flowchart TD
  plan["planner picks a step and gives its reason"] --> teach["tutor runs the step"]
  teach --> work["Learner works the problem"]
  work -->|"stuck"| point["checker finds the sticking point"]
  point --> word["tutor words the smallest hint"]
  word --> leak{"Contains the answer?"}
  leak -->|"yes"| word
  leak -->|"no"| work
  work -->|"submits"| grade["checker grades"]
  grade --> log["storage logs the attempt"]
  log --> recalc["mastery is recalculated"]
  recalc --> plan
```

The checker's note to the tutor has set fields only: where the learner is stuck and what kind of idea is missing. A solve after a hint counts as assisted. After submission, `session` can ask `checker` to release that one solution for discussion.

### One typed answer

```mermaid
flowchart TD
  type["Learner types and submits, one box per answer part"] --> done{"Finished?"}
  done -->|"not worked out"| fix["Learner fixes it, no penalty"]
  done -->|"yes"| read{"Can the helper read the LaTeX?"}
  read -->|"no, shows where"| fix
  read -->|"yes"| confirm{"Learner confirms the reading?"}
  confirm -->|"read it wrong"| fix
  fix --> type
  confirm -->|"yes"| grade["checker grades: code first, then model"]
  grade -->|"needs a model, none available"| queue["Waits in a queue"]
  queue --> log["Logged, mastery recalculated"]
  grade --> log
```

"Finished" is checked first and by our own code, because the LaTeX reader computes determinants, transposes and row reductions while reading. Without that check, typing the question back could be graded as the right answer.

### Everything a learner can put in

```mermaid
flowchart LR
  add["Add materials"] --> jobs --> map["Draft course map to correct"]
  answer["Submit an answer"] --> session
  stuck["Say you're stuck"] --> session
  dispute["Dispute a grade"] --> session
  override["Override the plan"] --> session
  session --> logged["Graded, hinted, rechecked or replanned, then logged"]
  exam["Take an exam"] --> exams --> misses["Pass, or misses mapped to topics"]
```

### Preparing a problem

```mermaid
flowchart TD
  job["jobs: fewer than 2 or 3 problems ready"] --> write["author writes a problem and solution"]
  write --> solve["checker solves it without seeing the author's solution"]
  solve --> agree{"Do they agree?"}
  agree -->|"no"| reject["Rejected"] --> write
  agree -->|"yes"| save["checker saves the solution, storage saves the problem"]
```

For proofs and essays, the checker lists the required steps before seeing the author's version, and each solution must meet both lists. Those results are labeled as checked by a model only.

### Importing materials

The helper extracts passages. Pages with damaged formulas go to a vision model. Suspected answer keys go through `jobs` to `checker`, which stores them with the solutions. `course_builder` drafts a map that lists gaps and conflicts, and the learner corrects it.

### Changing a record

Edit it in C++. The build writes one JSON schema for all records, and the `python_records` target runs `datamodel-code-generator` to write the Python version from that. The result is committed, and a test fails when it no longer matches the C++ records. The Python classes have the fields and types but not the limits, which C++ checks. The same schema tells a model what shape to answer in.

## Learning rules

All numbers are starting guesses. They live in one settings record so they can change without touching logic, and results are recalculated from the log.

| Rule | Value |
|---|---|
| Learned | 2 unaided solves on different problems. Unlocks topics that build on it |
| Mastered | A third unaided solve at least 7 days later. A miss brings the topic back |
| Reviews | After 2, 7, 21 and 60 days. A miss starts over |
| Next step | Missed prerequisites, then due reviews, then new topics. The learner can override |
| Unit exam | 80% unlocks the next unit. Only missed topics return for practice and a retest |
| Work code can't check | Counts only when two separate graders agree, and is labeled as model-graded |
| Token limit | 15,000 per model call |
| Prepared ahead | 2 or 3 problems |

## Decisions

| Decision | Why | Main drawback |
|---|---|---|
| New codebase, not a LearnHarness fork | Its chat-based context is what this app replaces; its AGPL license would carry over | Interface and import are built from nothing |
| C++20 and Qt 6 Widgets | Formulas and graphs draw natively, types are checked at compile time, lighter window | More code and slower changes than Python. All Python was the simpler option and the recommendation |
| Formulas by MicroTeX, graphs by Qt's painter | MicroTeX drew all 29 test formulas, including the row-reduction arrows JKQTPlotter can't, and needs only Qt. Simple graphs are little code | MicroTeX will probably get few fixes, and we write the graph code. See [Watching](#watching) |
| Python helper, separate process | SymPy and the LaTeX reader have no good C++ equivalent. A stuck calculation or broken file can be stopped without harming the app | Two languages, two builds, two test setups |
| JSON lines over standard input/output | Simple, same on both systems, easy to log and test | Page images must be passed as files |
| Records defined once, in C++ | A second hand-written copy would drift | A generation step in the build |
| A grade is its own record, apart from the attempt | An answer can wait for a grade, and a disputed grade gets a new one while the old one stays | Finding an attempt's current grade takes a lookup |
| Our own converter from JSON to the Python records | Plain dataclasses can't check JSON, and the job is small | We maintain it |
| One library per system | Boundaries are enforced by the build, not by discipline | More build files |
| Qt SQL, one connection per thread | Comes with Qt. Write-ahead mode lets one thread read while another saves | Storage and its tests depend on Qt |
| Solutions in a separate database | A leak needs a deliberate change, and an exported record can't contain answers | Two files to back up |
| Run the installed `claude`, API key later | Uses the existing subscription; exact control over what is sent | Its output format can change. See [Known risks](#known-risks) |
| Model set per role, warn if author and checker match | The same model may repeat its own mistake when checking | Models from one provider may share blind spots |
| Typed LaTeX, one labeled box per answer part | Exact, works for any subject, each part graded separately | Matrices are slow to type, and box count hints at the number of answers |
| Save path, fingerprint and passages, not files | Teaching works if a file moves, and changes are noticed | Figures are stored as page and position, so they need the original file |
| App separates answer keys on its own | Nothing for the learner to mark | A missed key could reach the tutor |
| Disputed grades get a recheck | History stays intact and wrong grades become measurable | A persuasive argument could sway a model |
| Tutor text streams; hints don't | Feels responsive, but a hint must pass the leak check first | A live channel from `session` to `window` |
| Backup of every attempt, plus full copies | No attempt is lost if the database breaks; the text file doubles as the export | Two places to write, so startup must check they match |
| MIT license | Short and widely understood | Says nothing about patents |
| Windows not blocked, not tested | Keeps the option at almost no cost | Real work remains if it is added |

## Libraries

**Dependency rule:** use Qt or Python built-ins first. Add a library only when writing our own would be larger or riskier, and record it here with the reason.

| Part | Library | License | Why it stays |
|---|---|---|---|
| Window, storage, programs | Qt 6 | LGPL | The app framework |
| Formulas | MicroTeX, [Telegram's fork](https://github.com/desktop-app/MicroTeX), at commit `590959dfeac364f1d6f85105a0959cc415c59890` | MIT; fonts OFL, Knuth and dsrom | Draws LaTeX notation with Qt's painter, with no LaTeX installed. The fork refuses extreme formulas that crash or hang the original. It has no releases, so it is pinned to a commit |
| Records | reflect-cpp | MIT | Validation and JSON schemas from one definition. Not yet 1.0, so pinned to v0.27.1 |
| Exact math | `sympy` (needs `mpmath`) | BSD | Symbols, calculus and exact matrices |
| Reading typed LaTeX | `latex2sympy2` 2.0 (needs `antlr4-python3-runtime`) | MIT | Widest notation found, including lists and sets |
| PDF | `pypdfium2` | BSD/Apache | Text, positions and page images |
| Word equations | `omml2latex` | Apache | Small, no dependencies; replaceable with our own |
| Sandbox | `wasmtime` | Apache | Runs untrusted Python sealed off, the same on both systems |

- **Python built-ins** read everything else: `zipfile`, `xml`, `json` and `html.parser` cover Word, PowerPoint, EPUB, Jupyter, web pages, transcripts and `.tex`.
- **Getting libraries:** CPM.cmake at pinned versions for C++, `uv` for Python, Qt from the system.
- **Development only:** Qt Test, `clang-format`, `clang-tidy`, `pytest`, `ruff`, `pyright`, `datamodel-code-generator`.
- **Later:** QtKeychain (BSD), when there is an API key to store.
- **Avoided for licensing:** sqlite_orm, PyMuPDF, EbookLib, Pandoc, SageMath, Qt Charts and Qt Graphs. Also the fonts in MicroTeX's `res/greek` and `res/cyrillic`, which are GPL: leave them out. Formulas draw the same without them, Greek letters included.
- **Avoided for size:** Qt PDF (on Arch it comes with the browser engine), `trafilatura`, `python-docx`, `python-pptx`, `pydantic`.

## Proposed, not yet decided

Confirm each with the user in the stage that needs it.

- Separate helper processes for imports and for checking answers, so a long import never delays a grade.
- A passage that might be an answer key stays hidden from the tutor until submission.
- `gateway` returns token counts with each reply and the caller saves them, since it can't reach `storage`.
- No solutions in logs, job records, saved helper messages or the attempt text file. Claude Code can leave some session files on disk even with saving turned off, so check what it keeps.
- `jobs` grades answers that waited for a model, and fetches source figures for `window`.
- At startup, compare the attempt text file with the database, report any mismatch, and make a copy that a crash skipped. Keep the last 10 copies.
- `session` and `exams` trigger backups: `storage` copies the learner database, `checker` the solutions.
- Log each prompt's version and model with every call, and test prompt changes on labeled examples.
- Measure learning as delayed unaided success per hour studied, calculated by `mastery`.
- Data goes in each operating system's standard folder. Prompts are files inside the system that uses them.

## Open

- **When explanations are checked.** `CLAUDE.md` requires an independent check of explanations, but streamed tutor text is on screen before one can run. Options: check right after and show corrections; prepare and check lessons ahead, streaming only discussion; or check before showing and give up streaming. Settle before stage 6.
- Whether the learner sees a list of the passages the app separated as answer keys.
- App name. "learn-harness" is close to LearnHarness.
- Where the 18.06SC files are.
- PowerPoint equations. No reader was found.
- How to package the app with Python inside it. Signing a bundled Python on macOS has caused others trouble.

## Watching

Check these when a stage starts.

- **JKQTPlotter.** It draws formulas and graphs in one LGPL library. On 2026-12-29 its good version, v5, was still a beta (v5.0.0-beta2), and the stable v4.0.3 mangled augmented matrices and nth roots. Reconsider it when v5 is released as stable. To replace MicroTeX it should also draw `\xrightarrow`, `\underbrace` and `smallmatrix`, and survive very deeply nested input.

  ```bash
  gh api repos/jkriege2/JKQtPlotter/releases/latest --jq '.tag_name + " " + .published_at'
  ```

## Unproven

| Claim | Tested in stage |
|---|---|
| MicroTeX draws the formulas the course uses, clearly, on both systems. Passed on Linux in throwaway code; a Mac is left | 1 |
| reflect-cpp and MicroTeX build on a Mac | 1 |
| The schema step produces correct Python dataclasses, and C++ rejects a bad value coming back. Passed on Linux in `round_trip_test`; a Mac is left | 1 |
| `latex2sympy2` reads the answers a learner really types | 4 |
| SymPy loads inside the sandbox. It needs `ctypes`, which that Python reportedly lacks | 4 |
| Token overhead of `claude` with our own prompt, no tools and no connectors is acceptable | 5 |

## Known risks

- **A clean drawing doesn't mean the LaTeX was right.** MicroTeX quietly finishes some unfinished input: `\frac{1}{2` draws as a half. Typed answers still need the helper's check.
- **Claude Code on a subscription.** Anthropic's docs say `--bare` will become the default for `claude -p` in a future release, and it ignores subscription logins. The API key route is the fallback.
- **Sharing the app.** Anthropic's terms require the Commercial Terms for running Claude Code inside a product, and each user must use their own login or key. Link Qt as separate library files to meet the LGPL. Review both before sharing.
- **Backups share a disk with the data.** They cover a damaged or deleted database, not a dead disk.
- **Our own file readers.** Unusual files will need fixes. Each reader is separate, so a library can replace one alone.
