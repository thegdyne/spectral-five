# Working together

How `stevebriggs-tech` and `thegdyne` work on this repo, with Codex and Claude Code. GitHub is
the shared memory: anything said only in a chat with an agent is lost to the other person, so
if it matters it goes in an issue or a PR.

## Where things go

| Kind of thing | Goes in |
|---|---|
| A task or a bug | An issue (Task template) |
| A question one of us has to decide | An issue, with the other person's `needs-` label (below) |
| A change | A pull request linked to its issue |
| What the plugin does | `docs/SPEC.md` |
| How the code does it | `docs/ARCHITECTURE.md` |
| History and decisions | Issues and PRs, not docs |

## Who edits what

`docs/SPEC.md`, `CLAUDE.md`, `AGENTS.md`, `CONTRIBUTING.md` and
`.github/workflows/` are ours: we edit them, and an agent proposes changes in its PR
description. `docs/ARCHITECTURE.md`,
`docs/MIDI.md` and `docs/LINUX.md` are kept up to date by the agents. `docs/CONTROLS.md`
is generated.

Try ideas on a branch freely; SPEC changes only when a behaviour is merged, in that PR, with
our approval.

## Pull requests

1. One short branch per issue off `main`.
2. Open it as a draft early; mark it ready when it builds, the tests pass and you've tried it
   in your host.
3. Say which issue it closes, what changed and how you tested it.
4. `main` needs a green `macOS` check and an approval.

## Starter releases

A starter release is a tag on the merged `main`, `starter-<version>`, with a `CHANGELOG.md`
heading of the same version. `VERSION` is the plugin's own version, for whatever plugin is built
from the starter: starter PRs leave it alone, so taking a starter release never changes a
plugin's version.

## Reviews

Each finding is either blocking (a bug, a failing test, a broken constraint) or a suggestion.
After two rounds of AI review, a human decides.

## Flagging the other person

Add `needs-stevebriggs-tech` or `needs-thegdyne` with one line saying what you need, and
remove it once answered. Leave a short handoff comment (done, next, open questions, how to
test) when you stop partway.

No new process, rules or requirements unless one of us asks for them.
