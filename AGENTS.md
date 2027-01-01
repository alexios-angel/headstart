# Instructions for AI assistants

- Read `docs/development.md` first. It has the map, the rules for headers, how a test looks, and
  the traps of compilers that have cost others hours.
- Run `./check` before you say that something works. CI runs the same script. While you work,
  `./check AREA` is quicker, and `./check --list` names the areas.
- Break new code on purpose, and see that a test notices.
- Measure what a header costs with `tools/cost.py NAME` before you commit it.
- Run `tools/status.py` when a header has got new names, and add a line to
  `docs/release-notes.md` when a user would notice the change.

## Visual Studio

Some tests don't compile there yet, so CI leaves its two jobs out. `docs/status.md` says how many they
are, and what is missing. This starts them on a branch of GitHub, and each lists all errors:

```sh
gh workflow run ci.yml --ref BRANCH -f jobs="msvc-14.29 msvc-14.4"
```

When a job passes, take `by_hand` away from it in `check`, and correct what `README.md` and
`docs/status.md` say.

## What has to stay true

- Everything works in C++17 and later, with GCC 10, clang 11, Xcode 16 and everything newer. MSVC
  can't compile all tests yet, and new code should keep to what MSVC 14.28 understands. The code and
  the types are the same in each C++, so files of different ones can be linked.
- No header includes a header of the standard library, but for `<new>`, `<initializer_list>`,
  `<compare>`, `<typeinfo>` and `<coroutine>`, and it works where these are missing, too. Tests may.
- A public header includes another one only if it can't work without that, as `stack` needs `deque`.
  What two of them share is in `detail/`, and each name there exists once in all headers.
- Only `system/` and `arch/` ask for the system or the processor. A new one is one file there and
  one line in the header that chooses. `docs/new-processor.md` goes through such a file.
- A name of the standard means here what it means there. Its type, its `noexcept` and its
  `constexpr` are promises: look them up in the standard or on cppreference, not in memory.
- Everything is constexpr, and is tested in a constant as well as at run time. What can't be goes
  into `docs/not-constexpr.md`, with the rule or the fault of a compiler that is in the way.
- No program runs slower for that. `is_constant_evaluated()` chooses between the two ways.
- A header costs the compiler at most half of what the one of the standard library costs, and
  should cost a quarter.
- An option that changes code changes the name of the inline namespace.
- What is in `ctc/` belongs to compile-time-containers and stays as it is.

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
