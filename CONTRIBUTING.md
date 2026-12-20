# Working on this repo

A solo repo: `thegdyne` works on it with Claude Code and Codex. It is made from
[Open Starter](https://github.com/thegdyne/open-starter). GitHub is the memory: anything said only in
a chat with an agent is lost to the next one, so if it matters it goes in an issue, a commit or a PR.

## Where things go

| Kind of thing | Goes in |
|---|---|
| A task or a bug | An issue (Task template) |
| A question for me to decide | An issue, labelled `needs-thegdyne` |
| A change | A branch, merged to `main` (below) |
| What the plugin does | `docs/SPEC.md` |
| How the code does it | `docs/ARCHITECTURE.md` |
| History and decisions | Issues, commits and PRs, not docs |

## Who edits what

`docs/SPEC.md`, `CLAUDE.md`, `AGENTS.md`, `CONTRIBUTING.md` and `.github/workflows/` are mine: I edit
them, and an agent proposes changes in its handoff or PR description. `docs/ARCHITECTURE.md`,
`docs/MIDI.md` and `docs/LINUX.md` are kept up to date by the agents. `docs/CONTROLS.md` is generated.

Try ideas on a branch freely; SPEC changes only when a behaviour is merged, in the same change.

## Changes

1. One short branch per change off `main`, named for the plugin and the change (`<plugin>-<change>`).
2. Merge it to `main` when it builds, the tests pass and it has been tried in a host. No PR or approval
   is needed; open one only if a CI run on the branch is wanted first.
3. A small fix can go straight to `main`.
4. Say in the commit or PR what changed and how it was tested.
5. A push to `main` runs the macOS build and tests. If it goes red, fixing it comes first.

## Reviews

Each finding is either blocking (a bug, a failing test, a broken constraint) or a suggestion.
After two rounds of AI review, I decide.

## Stopping partway

Leave a short handoff (done, next, open questions, how to test) in the issue or PR, and add
`needs-thegdyne` if something waits on me.

No new process, rules or requirements unless I ask for them.
