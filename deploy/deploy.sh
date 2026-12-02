#!/bin/bash
# ══════════════════════════════════════════════════════════════════════════════
# Redeploy — run from /opt/frzr after pushing new code to git
#
# Usage:
#   cd /opt/frzr && ./deploy/deploy.sh
# ══════════════════════════════════════════════════════════════════════════════
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"

echo "==> Pulling latest code..."
git pull

echo "==> Rebuilding and restarting containers..."
docker compose -f docker-compose.prod.yml --env-file deploy/.env.prod \
  up -d --build --remove-orphans

echo "==> Cleaning up old images..."
docker image prune -f

echo "==> Running containers:"
docker compose -f docker-compose.prod.yml ps
