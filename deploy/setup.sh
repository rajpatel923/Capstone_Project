#!/bin/bash
# ══════════════════════════════════════════════════════════════════════════════
# EC2 first-boot setup — run ONCE on a fresh Ubuntu 22.04 instance
# Installs Docker, Docker Compose, and clones the repo.
#
# Usage:
#   chmod +x setup.sh && ./setup.sh
# ══════════════════════════════════════════════════════════════════════════════
set -euo pipefail

REPO_URL="https://github.com/rajpatel923/Capstone_Project.git"   # ← update this
DEPLOY_DIR="/opt/frzr"

echo "==> Installing Docker..." 
curl -fsSL https://get.docker.com | sh
sudo usermod -aG docker "$USER"
sudo systemctl enable --now docker

echo "==> Installing Git..."
sudo apt-get update -qq
sudo apt-get install -y git

echo "==> Cloning repository to $DEPLOY_DIR..."
sudo git clone "$REPO_URL" "$DEPLOY_DIR"
sudo chown -R "$USER:$USER" "$DEPLOY_DIR"

echo ""
echo "✓ Setup complete. Next steps:"
echo ""
echo "  1. cd $DEPLOY_DIR"
echo "  2. cp deploy/.env.prod.example deploy/.env.prod"
echo "  3. nano deploy/.env.prod          # fill in every blank value"
echo "  4. nano deploy/Caddyfile          # domains are pre-filled; verify they match yours"
echo "  5. docker compose -f docker-compose.prod.yml --env-file deploy/.env.prod up -d --build"
echo ""
echo "  After step 5, Caddy fetches TLS certs automatically."
echo "  Make sure your domain's DNS A records point to this server's Elastic IP first."
echo ""
echo "  IMPORTANT: log out and back in (or run 'newgrp docker') so the docker"
echo "  group change takes effect before running docker commands."
