# MiniGit - Terminal-Based File Version Control System (C++)

## Project Overview

MiniGit is a lightweight, terminal-based version control system implemented in C++. Inspired by Git, it allows users to track file changes, manage commit history, create branches, and perform basic merges — all without any UI.

This is a simplified educational tool, not a production-ready system.

## Features

- `init` – Initialize a new repository
- `add <filename>` – Add a file to tracking/staging
- `commit -m "<message>"` – Commit tracked changes
- `log` – View commit history
- `checkout <commit_id | branch_name>` – Revert to a specific commit or branch
- `branch <branch_name>` – Create a new branch
- `merge <branch_name>` – Merge a branch into the current one (fast-forward only — see Limitations)
- `diff [filename]` – Show differences between the last commit and the working directory

## Directory Structure

```
MiniGit/
├── .minigit/               # Internal metadata directory (created at runtime)
│   ├── commits/            # All commit snapshots
│   ├── branches/           # Branch references
│   ├── staging/            # Staged files awaiting commit
│   └── HEAD.txt            # Points to current branch or commit
├── main.cpp                # Program entry point / command loop
├── repository.h/.cpp       # Core logic for repo management
├── utils.h/.cpp            # Helper functions (hashing, timestamps, file I/O)
└── README.md
```

## How to Build & Run

**Prerequisites:**
- C++17 or later (the build uses `<filesystem>`, which is not available in C++11)
- Linux/macOS/Windows terminal
- g++ or another C++17-compliant compiler

**Build:**
```bash
g++ -std=c++17 -o minigit main.cpp repository.cpp utils.cpp
```

**Run:**
```bash
./minigit
```

You'll be dropped into an interactive prompt where you can type commands like `init`, `add`, `commit`, etc. Type `help` at any time for the command list.

## Example Usage

```
> init
Repository initialized.

> add notes.txt
File 'notes.txt' staged for commit.

> commit -m "Initial commit"
Commit a1b2c3d4 created.

> log
Commit ID: a1b2c3d4
Message: Initial commit
Date: 2026-06-30 02:52:01

> branch dev
Branch 'dev' created.

> checkout dev
Switched to branch 'dev'.
```

## How It Works (Internals)

- **Hashing**: Commit IDs are generated with a simple djb2-based hash, not SHA-1. It's deterministic and good enough to produce stable, unique-looking IDs, but it is not cryptographically secure and is not collision-resistant. Don't present this as "the same algorithm Git uses" — it isn't.
- **Storage**: Each commit stores a full copy of every staged file at commit time (not a diff). This is simpler to implement correctly but is far less storage-efficient than real Git's delta compression — fine for a learning project, not for large files or long histories.
- **Branches**: A branch is just a text file containing a commit ID. `HEAD.txt` either contains `ref: <branch>` (attached) or a raw commit ID (detached).
- **Merge**: Only fast-forward merges are automatic. If two branches have diverged (neither is an ancestor of the other), MiniGit reports the divergence and refuses to merge automatically rather than silently overwriting files. True three-way merging with conflict markers is listed under Planned Improvements and is not implemented.

## Limitations

- No conflict resolution for diverging branches (see above).
- `diff` does line-by-line comparison against the immediate last commit only — no multi-commit diffing.
- No `.gitignore`-equivalent; you must `add` files individually.
- No remote/push/pull — this is local-only by design.

## Planned Improvements

- Conflict detection and resolution during merges (true three-way merge)
- Enhanced diffing between arbitrary commits, not just HEAD vs. working directory
- File compression for storage optimization
- Undo last commit

## Contribution

This is a learning project. If you'd like to contribute or suggest features, feel free to fork and submit a pull request.

## License

This project is open-source under the MIT License.
