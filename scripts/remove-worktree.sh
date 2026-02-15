#!/bin/bash

# Script to remove a git worktree and optionally delete the branch
# Usage: ./scripts/remove-worktree.sh <branch-name>

set -e

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m' # No Color

# Configuration
WORKTREES_DIR="../worktrees"

# Parse arguments
BRANCH_NAME="$1"

# Validate input
if [ -z "$BRANCH_NAME" ]; then
  echo -e "${RED}Error: Branch name is required${NC}"
  echo "Usage: $0 <branch-name>"
  echo "Example: $0 feature/new-calibration"
  exit 1
fi

# Get the absolute path to the repo root
REPO_ROOT=$(git rev-parse --show-toplevel)
WORKTREE_PATH="$REPO_ROOT/$WORKTREES_DIR/$BRANCH_NAME"

echo -e "${BLUE}Removing worktree for branch: ${GREEN}$BRANCH_NAME${NC}"
echo ""

# Check if worktree exists
if [ ! -d "$WORKTREE_PATH" ]; then
  echo -e "${YELLOW}Warning: Worktree directory not found: $WORKTREE_PATH${NC}"
  echo -e "${YELLOW}Checking git worktree list...${NC}"

  # Try to find worktree in git's list
  if git worktree list | grep -q "$BRANCH_NAME"; then
    echo -e "${BLUE}Found worktree in git list, attempting removal...${NC}"
  else
    echo -e "${RED}Error: Worktree not found in git worktree list${NC}"
    echo ""
    echo -e "${BLUE}Available worktrees:${NC}"
    git worktree list
    exit 1
  fi
fi

# Check if branch exists
BRANCH_EXISTS=0
if git show-ref --verify --quiet refs/heads/"$BRANCH_NAME"; then
  BRANCH_EXISTS=1
fi

# Check if branch has remote tracking
REMOTE_EXISTS=0
if git ls-remote --heads origin "$BRANCH_NAME" | grep -q "$BRANCH_NAME"; then
  REMOTE_EXISTS=1
fi

# Show status
echo -e "${BLUE}Status:${NC}"
echo -e "  Worktree path: ${GREEN}$WORKTREE_PATH${NC}"
if [ $BRANCH_EXISTS -eq 1 ]; then
  echo -e "  Local branch: ${GREEN}exists${NC}"
else
  echo -e "  Local branch: ${YELLOW}not found${NC}"
fi
if [ $REMOTE_EXISTS -eq 1 ]; then
  echo -e "  Remote branch: ${GREEN}exists on origin${NC}"
else
  echo -e "  Remote branch: ${YELLOW}not pushed${NC}"
fi
echo ""

# Confirm removal
read -p "$(echo -e ${YELLOW}Do you want to remove the worktree? \(y/n\) ${NC})" -n 1 -r
echo
if [[ ! $REPLY =~ ^[Yy]$ ]]; then
  echo -e "${BLUE}Cancelled.${NC}"
  exit 0
fi

# Remove the worktree
echo -e "${BLUE}Removing worktree...${NC}"
git worktree remove "$WORKTREE_PATH" --force
echo -e "${GREEN}✓ Worktree removed${NC}"
echo ""

# Handle local branch deletion
if [ $BRANCH_EXISTS -eq 1 ]; then
  read -p "$(echo -e ${YELLOW}Do you want to delete the local branch \""$BRANCH_NAME"\"? \(y/n\) ${NC})" -n 1 -r
  echo
  if [[ $REPLY =~ ^[Yy]$ ]]; then
    # Try safe delete first
    if git branch -d "$BRANCH_NAME" 2>/dev/null; then
      echo -e "${GREEN}✓ Local branch deleted${NC}"
    else
      echo -e "${YELLOW}Branch has unmerged changes${NC}"
      read -p "$(echo -e ${RED}Force delete the local branch? \(y/n\) ${NC})" -n 1 -r
      echo
      if [[ $REPLY =~ ^[Yy]$ ]]; then
        git branch -D "$BRANCH_NAME"
        echo -e "${GREEN}✓ Local branch force deleted${NC}"
      else
        echo -e "${BLUE}Local branch kept${NC}"
      fi
    fi
  else
    echo -e "${BLUE}Local branch kept${NC}"
  fi
  echo ""
fi

# Handle remote branch deletion
if [ $REMOTE_EXISTS -eq 1 ]; then
  read -p "$(echo -e ${YELLOW}Do you want to delete the remote branch on origin? \(y/n\) ${NC})" -n 1 -r
  echo
  if [[ $REPLY =~ ^[Yy]$ ]]; then
    git push origin --delete "$BRANCH_NAME"
    echo -e "${GREEN}✓ Remote branch deleted${NC}"
  else
    echo -e "${BLUE}Remote branch kept${NC}"
  fi
  echo ""
fi

# Prune stale worktree references
echo -e "${BLUE}Cleaning up worktree references...${NC}"
git worktree prune
echo -e "${GREEN}✓ Cleanup complete${NC}"
echo ""

echo -e "${GREEN}✓✓✓ All done!${NC}"
echo ""
echo -e "${BLUE}Summary:${NC}"
echo -e "  Worktree: ${GREEN}removed${NC}"
if [ $BRANCH_EXISTS -eq 1 ]; then
  if git show-ref --verify --quiet refs/heads/"$BRANCH_NAME"; then
    echo -e "  Local branch: ${YELLOW}kept${NC}"
  else
    echo -e "  Local branch: ${GREEN}deleted${NC}"
  fi
fi
if [ $REMOTE_EXISTS -eq 1 ]; then
  if git ls-remote --heads origin "$BRANCH_NAME" | grep -q "$BRANCH_NAME"; then
    echo -e "  Remote branch: ${YELLOW}kept${NC}"
  else
    echo -e "  Remote branch: ${GREEN}deleted${NC}"
  fi
fi
echo ""
