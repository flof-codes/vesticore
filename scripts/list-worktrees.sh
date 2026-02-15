#!/bin/bash

# Script to list all git worktrees
# Usage: ./scripts/list-worktrees.sh

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${BLUE}Git Worktrees:${NC}"
echo ""

git worktree list

echo ""
echo -e "${YELLOW}Commands:${NC}"
echo -e "  Create new: ${GREEN}./scripts/new-worktree.sh <branch-name>${NC}"
echo -e "  Remove: ${GREEN}git worktree remove <path>${NC}"
echo -e "  Prune stale: ${GREEN}git worktree prune${NC}"
