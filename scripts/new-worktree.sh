#!/bin/bash

# Script to create a new git worktree with a new branch
# Usage: ./scripts/new-worktree.sh <branch-name> [base-branch]

set -e

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m' # No Color

# Configuration
DEFAULT_BASE_BRANCH="v2/develop"
WORKTREES_DIR="../worktrees"

# Parse arguments
BRANCH_NAME="$1"
BASE_BRANCH="${2:-$DEFAULT_BASE_BRANCH}"

# Validate input
if [ -z "$BRANCH_NAME" ]; then
  echo -e "${RED}Error: Branch name is required${NC}"
  echo "Usage: $0 <branch-name> [base-branch]"
  echo "Example: $0 feature/new-calibration"
  echo "Example: $0 fix/ble-bug main"
  exit 1
fi

# Get the absolute path to the repo root
REPO_ROOT=$(git rev-parse --show-toplevel)
WORKTREE_PATH="$REPO_ROOT/$WORKTREES_DIR/$BRANCH_NAME"

echo -e "${BLUE}Creating new worktree...${NC}"
echo -e "  Branch: ${GREEN}$BRANCH_NAME${NC}"
echo -e "  Base: ${GREEN}$BASE_BRANCH${NC}"
echo -e "  Path: ${GREEN}$WORKTREE_PATH${NC}"
echo ""

# Check if branch already exists
if git show-ref --verify --quiet refs/heads/"$BRANCH_NAME"; then
  echo -e "${YELLOW}Warning: Branch '$BRANCH_NAME' already exists${NC}"
  read -p "Do you want to create a worktree for the existing branch? (y/n) " -n 1 -r
  echo
  if [[ ! $REPLY =~ ^[Yy]$ ]]; then
    exit 1
  fi
  CREATE_BRANCH_FLAG=""
else
  CREATE_BRANCH_FLAG="-b"
fi

# Create worktrees directory if it doesn't exist
mkdir -p "$REPO_ROOT/$WORKTREES_DIR"

# Check if worktree path already exists
if [ -d "$WORKTREE_PATH" ]; then
  echo -e "${RED}Error: Worktree directory already exists: $WORKTREE_PATH${NC}"
  exit 1
fi

# Create the worktree
echo -e "${BLUE}Creating worktree...${NC}"
if [ -n "$CREATE_BRANCH_FLAG" ]; then
  git worktree add $CREATE_BRANCH_FLAG "$BRANCH_NAME" "$WORKTREE_PATH" "$BASE_BRANCH"
else
  git worktree add "$WORKTREE_PATH" "$BRANCH_NAME"
fi

echo -e "${GREEN}✓ Worktree created successfully!${NC}"
echo ""
echo -e "${BLUE}Opening iTerm in worktree directory...${NC}"

# Open iTerm in the worktree directory
osascript <<EOF
tell application "iTerm"
  activate
  set newWindow to (create window with default profile)
  tell current session of newWindow
    write text "cd '$WORKTREE_PATH'"
    write text "clear"
    write text "echo '${GREEN}Worktree: $BRANCH_NAME${NC}'"
    write text "echo '${BLUE}Branch: $BRANCH_NAME${NC}'"
    write text "echo ''"
    write text "git status"
    write text "echo ''"
    write text "echo '${YELLOW}Ready to code! Run: claude${NC}'"
    write text "echo ''"
  end tell
end tell
EOF

echo -e "${GREEN}✓ iTerm window opened!${NC}"
echo ""
echo -e "${BLUE}Worktree Info:${NC}"
echo -e "  Path: ${GREEN}$WORKTREE_PATH${NC}"
echo -e "  Branch: ${GREEN}$BRANCH_NAME${NC}"
echo ""
echo -e "${YELLOW}To start Claude Code:${NC}"
echo -e "  cd $WORKTREE_PATH && claude"
echo ""
echo -e "${YELLOW}To remove this worktree later:${NC}"
echo -e "  git worktree remove $WORKTREE_PATH"
