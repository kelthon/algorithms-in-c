# Contributing

How changes are made in this repository: setup, branches, commits, issues
and pull requests. For *how the code itself is written*, see the
[Code Guidelines](docs/code-guidelines.md).

The project is currently maintained by a single contributor; this file
records the conventions so they stay consistent over time.

## Table of contents

- [Setup](#setup)
- [Build and test](#build-and-test)
- [Branches](#branches)
- [Commits](#commits)
- [Issues](#issues)
- [Pull requests](#pull-requests)
- [Further reading](#further-reading)

---

## Setup

| Tool | Needed for |
| --- | --- |
| CMake ≥ 4.3 | Configuring and building |
| GCC or Clang with C23 support | Compiling (`-std=c23`/`c2x`) |
| Criterion | Unit tests (found through `pkg-config`) |
| just ≥ 1.55 | Command shortcuts (`just build`, `just test`, `just fmt`, …) |
| clang-format | Formatting (`.clang-format` at the repo root) |
| Valgrind | Optional, for memory debugging |

## Build and test

```sh
just build        # configure + build (debug preset)
just test         # run all tests
just test-asan    # build with AddressSanitizer + UBSan and run all tests
just fmt --check  # verify formatting against .clang-format
```

Before opening a pull request, all four must succeed: the build without
warnings, the tests passing, no sanitizer errors or leaks, and clean
formatting.

- Writing tests: [Criterion Testing Guide](docs/criterion-guide.md)
- Debugging memory errors: [Memory Debugging Guide](docs/memory-debugging.md)
- Editor configuration (VS Code, Neovim, Vim, CLion): [Editor Setup](docs/editor-setup.md)

## Branches

```text
feat/<name> ─┐
fix/<name>  ─┼─► PR into dev ─► PR from dev into main
docs/<name> ─┘
```

| Branch | Purpose |
| --- | --- |
| `main` | Stable code. Only receives merges from `dev`. Default branch on GitHub (issue/PR templates are read from it). |
| `dev` | Integration branch. Every topic branch starts from and merges back into it. |
| `feat/<name>` | New data structure, algorithm or function (`feat/stack`, `feat/binary-search`). |
| `fix/<name>` | Bug fix, usually tied to an issue (`fix/list-insert-end`). |
| `docs/<name>` | Documentation-only changes. |

Keep topic branches short-lived and rebase them on `dev` before opening
the pull request:

```sh
git fetch origin
git rebase origin/dev
```

## Commits

Pull requests are merged with **rebase and merge**: every commit of the
branch lands on `dev` as is, with no merge commit and no squash. So each
commit must stand on its own:

- **It builds and the tests pass.** Anyone can check out any commit.
- **It does one thing.** A fix, its regression test and nothing else; a
  refactor separate from a behavior change.
- **It follows the message convention below.** Clean up `wip`/`fix typo`
  commits with `git rebase -i` before asking for the merge.

### Message convention

```text
type(scope): third-person present verb, lowercase, no trailing period

Optional body explaining *why* the change was made (wrap at 72 columns).
```

- **Subject**: at most 72 characters, in English.
- **type**:

  | Type | Use for |
  | --- | --- |
  | `feat` | New functionality |
  | `fix` | Bug fix |
  | `refactor` | Code change with no behavior change |
  | `test` | Adding or changing tests only |
  | `docs` | Documentation only |
  | `build` | CMake, presets, compiler flags |
  | `chore` | Tooling and repository maintenance (`justfile`, `.github`, …) |

- **scope**: the module or tool touched, e.g. `linked_list`, `utils`,
  `cmake`, `just`, `github`, `readme`, `tests`.
- **verb**: third-person present (`adds`, `fixes`, `replaces`), describing
  what the commit does.

Examples from the history:

```text
fix(linked_list): allows list_append on an empty list
refactor(callbacks): redesigns callback signatures around a context
build: adds asan preset and just test-asan
```

## Issues

Issues are written in English and opened through the forms in
`.github/ISSUE_TEMPLATE` (blank issues are disabled):

- **Bug Report**: one bug per issue, with a minimal C reproduction,
  expected vs. actual behavior and, for memory errors, the
  `just test-asan` or Valgrind output.
- **Feature Request**: the problem first, then the proposed API
  (sketch the declaration).

Related bugs that share a root cause can go in a single issue; say so in
its description.

## Pull requests

- Target `dev` (only `dev` targets `main`).
- Fill in `.github/pull_request_template.md`:
  - **Related Issues**: `Closes #N` closes the issue on merge,
    `Related to #N` only links it, `None` if there is no issue.
  - **Checklist**: build, tests, `test-asan`, formatting, commit
    convention and documentation of public API changes.
- A bug fix includes a regression test (see
  [Code Guidelines → Tests](docs/code-guidelines.md#tests-testsc)).

## Further reading

- [Code Guidelines](docs/code-guidelines.md): how the code is written, and why
- [API Usage Guide](docs/usage.md): ownership, callbacks and error handling from the caller's side
- [Criterion Testing Guide](docs/criterion-guide.md)
- [Memory Debugging Guide](docs/memory-debugging.md)
- [Editor Setup](docs/editor-setup.md)
