# Instructions for AI assistants

- Read `docs/development.md` first. It has the map, the rules for headers and how a test looks.
- Run `./check` before you say that something works. CI runs the same script. While you work,
  `./check AREA` is quicker, and `./check --list` names the areas.
- No header includes a header of the standard library, but for `<new>`, `<initializer_list>`,
  `<compare>`, `<typeinfo>` and `<coroutine>`. Tests may.
- A public name, its type, its `noexcept` and its `constexpr` are promises. Look them up in the
  standard or on cppreference, not in memory.
- Everything is constexpr, and is tested in a constant as well as at run time. What can't be
  goes into `docs/not-constexpr.md`, with the rule or the fault of a compiler that is in the way.
- Break new code on purpose, and see that a test notices.
- Measure what a header costs with `tools/cost.py NAME` before you commit it.
- Run `tools/status.py` when a header has got new names, and add a line to
  `docs/release-notes.md` when a user would notice the change.

## Commits

- Hooks check each commit. When one is refused, read every line of the list, mend the message or
  the code, and commit again. Never use `--no-verify`.
- Write `area: do x` as the subject, at most 75 characters. Then say why the change is made, and
  after that what it does, wrapped at 72.
- A commit that mends an older one says so in a line `Fixes: 123456789abc ("its subject")`.
- Write for a reader who has this repository and nothing else. Name no step of a plan, no file that
  git does not track, and nothing that was said in a conversation.
- One logical change to a commit, and all tests pass at each. Do not add a `Signed-off-by` line.
- End with `Co-Authored-By: <your model and version> <noreply@your-maker>`. Name the model, not the
  tool that runs it.
