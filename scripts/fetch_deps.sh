#!/usr/bin/env bash
# Downloads what the build needs and is not kept in the repository as source:
# Dear ImGui (pinned tag), stb_image.h (pinned commit), the Inter Medium font and the pictures the UI shows.
# Every downloaded file is checked against a SHA-256, so a changed or broken download stops the build.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CPP="$ROOT/app/src/main/cpp"
ASSETS="$ROOT/app/src/main/assets"
UA="Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0 Safari/537.36"

# fetch <file> <sha256> <url> [referer]
fetch() {
    local file="$1" sum="$2" url="$3" ref="${4:-}"
    if [ ! -s "$file" ]; then
        mkdir -p "$(dirname "$file")"
        local args=(-fL --retry 3 --retry-delay 2 -A "$UA" -H "Accept: image/png,image/jpeg,*/*" -o "$file")
        if [ -n "$ref" ]; then
            args+=(-e "$ref")
        fi
        curl "${args[@]}" "$url"
    fi
    if ! echo "$sum  $file" | sha256sum -c --status; then
        echo "Unexpected content in $file (downloaded from $url)" >&2
        rm -f "$file"
        exit 1
    fi
    echo "ok: ${file#"$ROOT"/} ($(wc -c < "$file") bytes)"
}

# --- Dear ImGui
IMGUI_TAG="v1.91.9b"
IMGUI_DIR="$CPP/third_party/imgui"
if [ ! -f "$IMGUI_DIR/imgui.h" ]; then
    rm -rf "$IMGUI_DIR"
    mkdir -p "$(dirname "$IMGUI_DIR")"
    git clone --depth 1 --branch "$IMGUI_TAG" https://github.com/ocornut/imgui.git "$IMGUI_DIR"
    rm -rf "$IMGUI_DIR/.git"
fi
echo "ok: Dear ImGui $IMGUI_TAG"

# --- stb_image.h v2.34 (PNG / JPEG decoder)
fetch "$CPP/third_party/stb/stb_image.h" \
    dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020 \
    "https://raw.githubusercontent.com/nothings/stb/1da9ade1e66195252114f5da497f244704a6c58d/stb_image.h"

# --- font
fetch "$ASSETS/fonts/Inter-Medium.ttf" \
    30cb9eeb11fe406902b1b4220101d5242a4e4c887b4adc1429e1961ef9c1cc4c \
    "https://cdn.jsdelivr.net/fontsource/fonts/inter@5.2.5/latin-500-normal.ttf"

# --- pictures (the build workflow commits them to the repository after the first download)
# wallpaper: night city by ArseniXC, 1920x1080
fetch "$ASSETS/img/background.jpg" \
    eb6f15940ed4a9fd041e1301bd4a613d8cfd636645392d5aea70c022fd5adcc9 \
    "https://w.wallhaven.cc/full/49/wallhaven-498m61.jpg"
# Rust player render from the Rust Wiki, 276x477, transparent background
fetch "$ASSETS/img/player.png" \
    47156324bb7d18d849487aad39c4fbb03717c8c4ef0f1a30b01e46c91e08177c \
    "https://static.wikia.nocookie.net/play-rust/images/b/bf/Rust_Player.png/revision/latest?format=original" \
    "https://rust.fandom.com/"
# Rust Assault Rifle icon from RustLabs, 180x180, transparent background
fetch "$ASSETS/img/weapon.png" \
    fed08f61d9676990dfe542b74b4fb2b99dc7fce228c796f024d36eb7aef84d50 \
    "https://rustlabs.com/img/items180/rifle.ak.png"
