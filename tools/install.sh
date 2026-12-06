#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

GAME_DIR=""
DLL_PATH=""
UNINSTALL=0

usage() {
    cat <<'EOF'
Usage: ./tools/install.sh [OPTIONS] [GAME_DIR]

Installs SC3K-ModernHotkeys.dll and default SC3K-ModernHotkeys.ini for
SimCity 3000 Unlimited on Linux (Steam / Proton).

Options:
  --game-dir PATH    Path to 'SimCity 3000 Unlimited' (auto-detected from Steam if omitted)
  --dll PATH         Path to prebuilt SC3K-ModernHotkeys.dll
  --uninstall        Remove SC3K-ModernHotkeys.dll from Apps/
  -h, --help         Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --game-dir) GAME_DIR="$2"; shift 2 ;;
        --dll) DLL_PATH="$2"; shift 2 ;;
        --uninstall) UNINSTALL=1; shift ;;
        -h|--help) usage; exit 0 ;;
        -*) echo "Unknown option: $1" >&2; usage >&2; exit 1 ;;
        *) GAME_DIR="$1"; shift ;;
    esac
done

find_game_dir() {
    if [[ -n "$GAME_DIR" ]]; then
        echo "$GAME_DIR"
        return 0
    fi
    python3 - <<'PY'
import re
from pathlib import Path

home = Path.home()
roots = [
    home / ".local/share/Steam",
    home / ".steam/steam",
    home / ".steam/root",
    home / ".var/app/com.valvesoftware.Steam/.local/share/Steam",
]
libs = []
seen = set()
for r in roots:
    if str(r) not in seen:
        seen.add(str(r))
        libs.append(r)
    vdf = r / "steamapps/libraryfolders.vdf"
    if vdf.is_file():
        for m in re.finditer(r'"path"\s+"([^"]+)"', vdf.read_text(encoding="utf-8", errors="ignore")):
            p = Path(m.group(1).replace("\\\\", "/"))
            if str(p) not in seen:
                seen.add(str(p))
                libs.append(p)

for lib in libs:
    cand = lib / "steamapps/common/SimCity 3000 Unlimited"
    if (cand / "Apps/SC3U.exe").is_file():
        print(cand)
        break
PY
}

RESOLVED_DIR="$(find_game_dir)"
if [[ -z "$RESOLVED_DIR" || ! -f "$RESOLVED_DIR/Apps/SC3U.exe" ]]; then
    echo "Error: Could not locate SimCity 3000 Unlimited (Apps/SC3U.exe not found)." >&2
    echo "Pass the path explicitly: $0 \"/path/to/SimCity 3000 Unlimited\"" >&2
    exit 1
fi

echo "==> Game directory: $RESOLVED_DIR"

if [[ "$UNINSTALL" -eq 1 ]]; then
    rm -f "$RESOLVED_DIR/Apps/SC3K-ModernHotkeys.dll"
    echo "Removed $RESOLVED_DIR/Apps/SC3K-ModernHotkeys.dll"
    exit 0
fi

if [[ -z "$DLL_PATH" ]]; then
    for cand in \
        "$ROOT_DIR/SC3K-ModernHotkeys.dll" \
        "$ROOT_DIR/build/Release/SC3K-ModernHotkeys.dll" \
        "$ROOT_DIR/build/SC3K-ModernHotkeys.dll" \
        "$ROOT_DIR/dist/SC3K-ModernHotkeys.dll"; do
        if [[ -f "$cand" ]]; then
            DLL_PATH="$cand"
            break
        fi
    done
fi

if [[ -z "$DLL_PATH" || ! -f "$DLL_PATH" ]]; then
    echo "Error: SC3K-ModernHotkeys.dll not found." >&2
    echo "Download a release zip (built with MSVC Win32) or pass --dll /path/to/SC3K-ModernHotkeys.dll." >&2
    exit 1
fi

cp "$DLL_PATH" "$RESOLVED_DIR/Apps/SC3K-ModernHotkeys.dll"
chmod +x "$RESOLVED_DIR/Apps/SC3K-ModernHotkeys.dll"
echo "==> Installed $RESOLVED_DIR/Apps/SC3K-ModernHotkeys.dll"

if [[ ! -f "$RESOLVED_DIR/Apps/SC3K-ModernHotkeys.ini" && -f "$ROOT_DIR/config/SC3K-ModernHotkeys.ini.example" ]]; then
    cp "$ROOT_DIR/config/SC3K-ModernHotkeys.ini.example" "$RESOLVED_DIR/Apps/SC3K-ModernHotkeys.ini"
    echo "==> Created $RESOLVED_DIR/Apps/SC3K-ModernHotkeys.ini"
fi

cat <<EOF

Installation complete!
  - Plugin DLL:  $RESOLVED_DIR/Apps/SC3K-ModernHotkeys.dll
  - Config file: $RESOLVED_DIR/Apps/SC3K-ModernHotkeys.ini

Launch SimCity 3000 Unlimited and press Ctrl+Alt+Shift+C -> HotkeysHelp to view active bindings!
EOF
