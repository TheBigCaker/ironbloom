#!/usr/bin/env bash
# What is actually on GitHub. This does not push and does not create commits: the repo is
# updated from the chat session that owns it, through the GitHub commit tool, and this
# script only reports what landed there.
#
# It compares every file present on main against the working copy by git blob hash, which is
# the same check used after each push.
#
# Usage: ./finish.sh   (from the repo root, or from wherever this file sits)
set -euo pipefail
cd "$(dirname "$0")"

repo="$(git rev-parse --show-toplevel 2>/dev/null || true)"
if [ -z "$repo" ]; then
  echo "this file is not inside a git clone of the repo" >&2
  exit 1
fi
cd "$repo"

git fetch -q origin main

echo "remote:  $(git remote get-url origin)"
echo "branch:  main"
echo "head:    $(git rev-parse origin/main)"
echo "subject: $(git log -1 --format=%s origin/main)"
echo

checked=0
differ=0
while IFS= read -r f; do
  [ -f "$f" ] || continue
  checked=$((checked + 1))
  if [ "$(git rev-parse "origin/main:$f")" != "$(git hash-object "$f")" ]; then
    echo "  differs: $f"
    differ=$((differ + 1))
  fi
done < <(git ls-tree -r --name-only origin/main)

echo "compared $checked files against main: $differ differ"
