#!/bin/bash
# Push in den GitHub-Fork sobald ein Token vorliegt.
# Token einmalig ablegen:  echo -n "TOKEN" > .git/.github-token
# (liegt in .git/ und wird niemals committet)
set -euo pipefail
cd "$(dirname "$0")/.."

if [ ! -f .git/.github-token ]; then
    echo "Kein Token gefunden."
    echo "Erstelle einen fine-grained PAT (nur Repo marv-in1/supertux-dsi,"
    echo "Contents: Read and write) und lege ihn ab:"
    echo "  echo -n 'github_pat_...' > .git/.github-token"
    exit 1
fi

TOKEN=$(cat .git/.github-token)
REMOTE_URL="https://x-access-token:${TOKEN}@github.com/marv-in1/supertux-dsi.git"

git remote set-url origin "$REMOTE_URL" 2>/dev/null || git remote add origin "$REMOTE_URL"
git push -u origin master
echo "Push OK."
# Token aus der Remote-URL entfernen (Sicherheit), Helper greift beim naechsten Push wieder
git remote set-url origin "https://github.com/marv-in1/supertux-dsi.git"
