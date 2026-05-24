#!/bin/sh
# Sends a message via Telegram Bot API
# Usage: sh scripts/telegram.sh "message text"
# Requires: BOT_TOKEN and CHAT_ID in .env file in project root

SCRIPT_DIR="$(dirname "$0")"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
ENV_FILE="$PROJECT_DIR/.env"

if [ -f "$ENV_FILE" ]; then
    . "$ENV_FILE"
fi

BOT_TOKEN="${BOT_TOKEN:-}"
CHAT_ID="${CHAT_ID:-}"

if [ -z "$BOT_TOKEN" ] || [ -z "$CHAT_ID" ]; then
    echo '{"error":"BOT_TOKEN and CHAT_ID required in .env"}'
    exit 1
fi

TEXT="${1:-Hello from backend-tablet}"

RESPONSE=$(curl -s -X POST \
    "https://api.telegram.org/bot${BOT_TOKEN}/sendMessage" \
    -d "chat_id=${CHAT_ID}" \
    -d "text=${TEXT}" \
    -d "parse_mode=Markdown" 2>/dev/null)

echo "$RESPONSE"
