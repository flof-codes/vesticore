# Development Scripts

This directory contains utility scripts for the VestiCore project.

## Worktree Management

Git worktrees allow you to work on multiple branches simultaneously without switching branches in your main directory.

### Creating a New Worktree

```bash
./scripts/new-worktree.sh <branch-name> [base-branch]
```

**Examples:**
```bash
# Create a feature branch from develop (default)
./scripts/new-worktree.sh feature/new-calibration

# Create a fix branch from main
./scripts/new-worktree.sh fix/ble-bug main

# Create a feature branch with custom base
./scripts/new-worktree.sh feature/audio-updates develop
```

**What it does:**
1. Creates a new branch from the base branch (default: `develop`)
2. Creates a worktree in `../worktrees/<branch-name>`
3. Opens iTerm in the worktree directory
4. Shows git status and ready message

**After the worktree is created:**
- iTerm window opens automatically
- Run `claude` to start Claude Code in that worktree

### Listing Worktrees

```bash
./scripts/list-worktrees.sh
```

Shows all active worktrees and useful commands.

### Removing a Worktree

When you're done with a feature, use the automated script:

```bash
./scripts/remove-worktree.sh <branch-name>
```

**Examples:**
```bash
# Remove a feature branch worktree
./scripts/remove-worktree.sh feature/new-calibration

# Remove a fix branch worktree
./scripts/remove-worktree.sh fix/ble-bug
```

**What it does:**
1. Removes the worktree directory from `../worktrees/<branch-name>`
2. Prompts to delete the local branch
3. If pushed remotely, prompts to delete the remote branch on origin
4. Cleans up stale worktree references

**Interactive prompts:**
- Confirm worktree removal
- Choose to delete local branch (safe delete, then force delete if unmerged)
- Choose to delete remote branch (if it exists on origin)

**Manual removal (if needed):**
```bash
# Remove the worktree manually
git worktree remove ../worktrees/<branch-name>

# Delete the branch manually (after merging)
git branch -d <branch-name>

# Delete remote branch manually
git push origin --delete <branch-name>
```

### Cleaning Up Stale Worktrees

```bash
# Remove references to deleted worktrees
git worktree prune
```

## Worktree Directory Structure

```
ba-25-vestibulartraining/          # Main repo (master worktree)
../worktrees/
  ├── feature/new-calibration/     # Worktree for feature branch
  ├── fix/ble-bug/                 # Worktree for bugfix
  └── feature/audio-updates/       # Another feature worktree
```

## Benefits of Worktrees

- **Work on multiple features**: No need to stash or commit incomplete work
- **Parallel testing**: Test different branches simultaneously
- **Quick context switching**: Each worktree has its own working directory
- **Independent Claude sessions**: Run Claude in different worktrees without conflicts

## Tips

- Keep worktrees focused on a single feature or fix
- Clean up completed worktrees to avoid clutter
- Use descriptive branch names (e.g., `feature/name` or `fix/issue`)
- The main repo at `ba-25-vestibulartraining/` remains your primary workspace
