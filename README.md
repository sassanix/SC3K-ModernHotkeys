# SC3K-ModernHotkeys

Customizable modern city-builder hotkeys, direct speed jumps, smart zoning-density cyclers, underground view toggles, safety guards, and mouse thumb-button bindings for **SimCity 3000 Unlimited** — built as a native 32-bit GZCOM DLL plugin (`SC3K-ModernHotkeys.dll`) on [`sc3k-gzcom-dll`](https://github.com/0xC0000054/sc3k-gzcom-dll).

Works on **Windows 10/11** and **Linux (Steam / Proton + Gamescope)** with zero external dependencies.

---

## Why Use SC3K-ModernHotkeys?

SimCity 3000 Unlimited has hardcoded 1999 hotkeys that cannot be rebound in-game and create real friction on modern setups:

1. **Restores zoning lost to WASD camera mods:** `SC3K-ModernCamera` uses `W`/`A`/`S`/`D`/`Q`/`E` for camera pan/rotate — which overwrites SC3K's stock Residential (`Q`/`A`/`Z`) and Commercial (`W`/`S`/`X`) zoning keys. `SC3K-ModernHotkeys` gives you clean single-key smart density cycling on `Z` / `X` / `C` (`Light → Medium → Dense`) plus direct `Shift+Z` / `Shift+X` / `Shift+C` for high density, while leaving `WASD`/`QE` completely untouched.
2. **Modern speed & pause controls:** Stock SC3K has no direct speed-jump keys (only `P` to pause and `Ctrl+Shift+Plus`/`Minus` to step speed). `SC3K-ModernHotkeys` adds `Space` to pause/resume and `1`–`4` to jump straight to Turtle / Llama / Cheetah / African Swallow (`5` pauses).
3. **Instant underground views:** Stock SC3K has no hotkey to toggle Underground Water Pipes or Subway view. `Tab` cycles `Surface → Pipes → Subway → Surface`, `Shift+Tab` returns to Surface, `` ` `` toggles Pipes, and `` Shift+` `` toggles Subway.
4. **Safety fixes for modern setups:**
   - **Blocks `F12`** from hiding/showing the SC3K toolbar every time you take a Steam screenshot (moves UI toggle to `F11`).
   - **Replaces `F5`** (stock *"Start New City"*) with **Quick-Save** (`save_city`).
5. **Mouse thumb buttons & optional quick right-click cancel:** Bind `Mouse4` (`Cancel Tool`) and `Mouse5` (`Bulldoze`), plus optional quick stationary right-click to cancel the active tool without touching SC3K's right-click drag scrolling.
6. **Fully customizable INI + live hot-reload:** Rebind any of **70+ SC3K actions** (plus multi-tier tool cyclers) to any key or modifier combo without restarting the game.

---

## Default Keymap (`modern` preset)

Designed from day one for **zero conflicts** with [`SC3K-ModernCamera`](https://github.com/UncleUncleRj/SC3K-ModernCamera) (`W/A/S/D/Q/E`) and [`SC3K-CustomMusic`](https://github.com/sassanix/SC3K-CustomMusic) (`Alt+P`, `Alt+]`, `Alt+[`, `Alt+=`, `Alt+-`, `Alt+M`, Media keys).

| Key / Button | Action | Stock SC3K Behavior |
|---|---|---|
| `Space` | **Pause / Resume** | Center on cursor |
| `1` / `2` / `3` / `4` | **Direct Speed: Turtle / Llama / Cheetah / African Swallow** | Zoom levels 1–4 *(still available via scroll wheel / `+`/`-`)* |
| `5` | **Pause Simulation** | Zoom level 5 |
| `Z` | **Cycle Residential** (`Light → Med → Dense`) | Dense Residential only |
| `X` | **Cycle Commercial** (`Light → Med → Dense`) | Dense Commercial only |
| `C` | **Cycle Industrial** (`Light → Med → Dense`) | Dense Industrial only |
| `Shift+Z` / `Shift+X` / `Shift+C` | **Direct Dense R / C / I Zoning** | *(none)* |
| `Tab` | **Cycle View:** `Surface → Water Pipes → Subway → Surface` | *(none)* |
| `Shift+Tab` | **Return to Surface View** | *(none)* |
| `` ` `` *(Backtick)* | **Toggle Underground Water Pipes View** | *(none)* |
| `` Shift+` `` | **Toggle Underground Subway View** | *(none)* |
| `Home` | **Center Camera on City Home** | *(none)* |
| `F5` | **Save City** | Start New City |
| `F11` | **Toggle UI Panels** | *(none)* |
| `F12` | **Blocked** *(protects Steam screenshots)* | Toggle UI Panels |
| `Mouse4` *(Thumb Back)* | **Cancel Tool / Pointer** | *(none)* |
| `Mouse5` *(Thumb Forward)* | **Demolish / Bulldoze** | *(none)* |

> All stock SC3K keys you don't override (`B` Bulldoze, `R` Road, `L` Power Lines, `I` Water Pipes, `G` Grid, `F1`–`F4` dialogs, `Ctrl+S`, `Esc`, etc.) continue to work normally.
> Hotkeys are automatically disabled whenever a modal dialog, save/load box, rename field, or cheat box has keyboard focus.

### Built-In Presets

Switch presets in `SC3K-ModernHotkeys.ini` or live in-game with `HotkeysPreset <name>`:

- **`modern`** *(default)* — Full keymap above.
- **`wasd_minimal`** — Minimal footprint for purists using `SC3K-ModernCamera`: only restores `Z`/`X`/`C` (+ `Shift+Z/X/C`) zoning cyclers, `F5` Save safety, and `F12` Steam guard. Leaves `Space` and `1`–`5` completely stock.
- **`classic`** — Zero preset overrides; only your own explicit `[bindings]` entries in `SC3K-ModernHotkeys.ini` are active.

---

## Installation

### Prerequisites

`SC3K-ModernHotkeys.dll` is a standard GZCOM DLL plugin that requires `SC3U.exe` to load DLL plugins (e.g. via [`sc3k-gzcom-dll`](https://github.com/0xC0000054/sc3k-gzcom-dll) / [SimCity 3000 Modern Patch](https://github.com/sassanix/simcity-3000-modern-patch)).

### Windows 10 / 11

1. Download `SC3K-ModernHotkeys-win32.zip` from Releases (or build with MSVC Win32 below) and extract it.
2. Run the PowerShell installer (or copy `SC3K-ModernHotkeys.dll` directly into `<SC3KU>\Apps\`):
   ```powershell
   .\tools\install.ps1
   ```
   *(Pass `-GameDir "D:\Games\SimCity 3000 Unlimited"` if installed in a custom location, or `-Uninstall` to remove.)*

### Linux (Steam / Proton)

1. Download and extract `SC3K-ModernHotkeys-win32.zip`.
2. Run the installer:
   ```bash
   ./tools/install.sh
   ```
   *(Pass `--game-dir "/path/to/SimCity 3000 Unlimited"` for custom Steam libraries, or `--uninstall` to remove.)*

---

## In-Game Commands (`Ctrl+Alt+Shift+C`)

Open SC3K's cheat dialog (`Ctrl+Alt+Shift+C`) and run any command below — changes save automatically to your INI:

| Command | Description |
|---|---|
| `ModernHotkeys` | Toggle plugin **On / Off** |
| `HotkeysPreset <modern\|wasd_minimal\|classic>` | Switch preset live |
| `HotkeysBlockF12` | Toggle blocking `F12` from toggling SC3K's toolbar |
| `HotkeysRightClick` | Toggle quick stationary right-click to cancel active tool |
| `HotkeysList` | Display all currently active bindings |
| `HotkeysReload` | Hot-reload `SC3K-ModernHotkeys.ini` without restarting |
| `HotkeysHelp` | Show quick reference and active config file path |

---

## Configuration (`SC3K-ModernHotkeys.ini`)

The plugin looks for its config file in this order:
1. `<SC3KU>\Apps\SC3K-ModernHotkeys.ini` *(portable, next to the DLL)*
2. `<Documents>\SimCity\SC3K-ModernHotkeys\SC3K-ModernHotkeys.ini` *(auto-created on first run)*

See [`config/SC3K-ModernHotkeys.ini.example`](config/SC3K-ModernHotkeys.ini.example) for the complete list of **70+ action names** and examples. Example customization:

```ini
[general]
enabled = true
preset = modern
block_f12_toolbar = true
right_click_cancels_tool = true
ticker_feedback = true

[bindings]
# Restore stock Zoom 5 on key `5`
5 = none
# Add custom quick-load on F6 and road/highway/bus cycler on R
F6 = load_city
R = cycle_roads
# Bind Shift+Space to Center on Cursor
Shift+Space = center_on_cursor
```

After editing, type `HotkeysReload` in the cheat box to apply changes immediately.

---

## Building from Source

> **Important ABI note:** Retail `SC3U.exe` is a 32-bit MSVC x86 executable. Release DLLs **must** be built with **MSVC Win32 (`-A Win32`)** so x86 `__thiscall` and virtual method table layouts match `SC3U.exe`.

### Windows (MSVC Win32)

```powershell
cmake -B build -A Win32 -DSC3K_BUILD_PLUGIN=ON -DSC3K_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Output DLL: `build\Release\SC3K-ModernHotkeys.dll` (statically linked `/MT` — zero VC++ runtime DLL dependencies).

### Linux (Native C++ Unit Tests)

```bash
cmake -B build-linux -DSC3K_BUILD_PLUGIN=OFF -DSC3K_BUILD_TESTS=ON
cmake --build build-linux -j
ctest --test-dir build-linux --output-on-failure
```

---

## Credits & License

- `SC3K-ModernHotkeys` original source code is licensed under the **MIT License** ([`LICENSE`](LICENSE)).
- Uses [`0xC0000054/sc3k-gzcom-dll`](https://github.com/0xC0000054/sc3k-gzcom-dll) (LGPL-2.1-or-later) — see [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt).
