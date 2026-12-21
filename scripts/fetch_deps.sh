#!/usr/bin/env bash
# Downloads the two external pieces the build needs: Dear ImGui (pinned tag) and the Inter Medium font.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMGUI_TAG="v1.91.9b"
IMGUI_DIR="$ROOT/app/src/main/cpp/third_party/imgui"
FONT_URL="https://cdn.jsdelivr.net/fontsource/fonts/inter@5.2.5/latin-500-normal.ttf"
FONT_DIR="$ROOT/app/src/main/assets/fonts"
FONT_FILE="$FONT_DIR/Inter-Medium.ttf"

if [ ! -f "$IMGUI_DIR/imgui.h" ]; then
    rm -rf "$IMGUI_DIR"
    mkdir -p "$(dirname "$IMGUI_DIR")"
    git clone --depth 1 --branch "$IMGUI_TAG" https://github.com/ocornut/imgui.git "$IMGUI_DIR"
    rm -rf "$IMGUI_DIR/.git"
fi
echo "Dear ImGui $IMGUI_TAG: $IMGUI_DIR"

if [ ! -s "$FONT_FILE" ]; then
    mkdir -p "$FONT_DIR"
    curl -fL --retry 3 --retry-delay 2 -o "$FONT_FILE" "$FONT_URL"
fi
# A TrueType file starts with 00 01 00 00. Anything else means the download returned an error page.
if [ "$(head -c 4 "$FONT_FILE" | od -An -tx1 | tr -d ' \n')" != "00010000" ]; then
    echo "Font download is not a TTF file: $FONT_FILE" >&2
    rm -f "$FONT_FILE"
    exit 1
fi
echo "Font: $FONT_FILE ($(wc -c < "$FONT_FILE") bytes)"
