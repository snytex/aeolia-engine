#!/usr/bin/env bash

# Exit immediately if any command fails
set -e

echo "=== Alloy Engine Git Sync ==="

# 1. Initialize git if not already initialized
if [ ! -d ".git" ]; then
    echo "[+] Initializing local Git repository..."
    git init
fi

# 2. Ensure remote origin is configured correctly
if git remote get-url origin > /dev/null 2>&1; then
    git remote set-url origin git@github.com:snytex/alloy-engine.git
else
    echo "[+] Adding remote origin..."
    git remote add origin git@github.com:snytex/alloy-engine.git
fi

# 3. Ensure .gitignore exists and excludes the build folder
if [ ! -f ".gitignore" ]; then
    echo "[+] Creating .gitignore..."
    echo "build/" > .gitignore
else
    if ! grep -q "build" .gitignore; then
        echo "[+] Adding build/ to .gitignore..."
        echo "build/" >> .gitignore
    fi
fi

# 4. Stage all changes (automatically respects .gitignore and skips build/)
echo "[+] Staging changes..."
git add .

# 5. Check if there are changes to commit, then prompt for a message
if git diff-index --quiet HEAD -- 2>/dev/null; then
    echo "[i] No new changes to commit. Proceeding to push..."
else
    read -p "Enter commit message: " commit_msg
    if [ -z "$commit_msg" ]; then
        commit_msg="Engine update"
    fi
    git commit -m "$commit_msg"
fi

# 6. Prompt for target branch (defaults to 'main' if left empty)
read -p "Enter branch to push to [main]: " branch_name
branch_name="${branch_name:-main}"

# 7. Ensure local branch matches the chosen branch name
current_branch=$(git branch --show-current 2>/dev/null || echo "")
if [ "$current_branch" != "$branch_name" ]; then
    echo "[+] Switching/creating branch '$branch_name'..."
    git checkout -B "$branch_name"
fi

# 8. Push to GitHub
echo "[+] Pushing to origin/$branch_name..."
git push -u origin "$branch_name"

echo "=== Successfully pushed to GitHub! ==="
