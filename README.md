# Red Dead Redemption 2 on Apple Silicon with CrossOver

Unofficial community notes for running the Steam version of Red Dead Redemption 2 on an Apple Silicon Mac through CrossOver 26.1, D3DMetal, and the game's DirectX 12 path.

This guide is not affiliated with Rockstar Games, CodeWeavers, Apple, Valve, or AMD. It documents one working setup and the fixes that made the launcher and game usable.

## Tested setup

| Component | Value |
| --- | --- |
| Mac | MacBook Pro 16-inch, Apple M1 Max, 32-core GPU, 64 GB unified memory |
| macOS | 15.7.3 |
| CrossOver | 26.1 |
| Bottle | Windows 10 64-bit |
| Game | Red Dead Redemption 2, Steam build |
| Graphics path | DirectX 12 in-game, translated by D3DMetal |
| Target | 2560x1440 with FSR 2 Quality |
| Controller | DualShock 4 over USB, passed through by Wine HID to XInput |

Expected result after the launcher fix and tuning: roughly 58-67 FPS in many open-world areas at 1440p with FSR 2 Quality and a balanced preset, with lower frame rates in dense towns. Dense city scenes remain the hard case for this translation stack.

## Repository contents

| Path | Purpose |
| --- | --- |
| `src/socialclubhelper-shim.c` | Win32 argv-rewrite shim for Rockstar's `SocialClubHelper.exe`. |
| `scripts/launch-rdr2-crossover.sh` | Steam-aware launcher script with robust login detection and an auto-continue prompt. |
| `examples/cxbottle.conf` | Example CrossOver bottle environment block for D3DMetal, ESync, and the Metal HUD. |
| `docs/esync-msync-ab.md` | Practical ESync vs MSync A/B test plan. |

## 1. CrossOver bottle baseline

Create or use a Windows 10 64-bit CrossOver bottle, install Steam, and install or attach the existing RDR2 Steam library.

Use:

```text
CrossOver bottle: Windows 10 64-bit
CrossOver advanced graphics: D3DMetal
RDR2 graphics API: DirectX 12
```

Do not switch to DXVK for this game. RDR2's modern path is DirectX 12, and D3DMetal is the practical CrossOver route for DirectX 12 on Apple Silicon.

## 2. Fix the Rockstar sign-in blocker

### Symptom

The Rockstar launcher opens but the sign-in UI is blank or never paints. Steam and the Rockstar processes may be running correctly, but the launcher stalls before the visible sign-in form.

### Root cause

Rockstar starts Chromium Embedded Framework helper processes with:

```text
--use-gl=swiftshader
```

Modern Chromium no longer supports the old standalone SwiftShader GL implementation through that flag. Under Wine/CrossOver, the renderer can crash-loop before it paints the launcher UI.

SwiftShader is still reachable through ANGLE:

```text
--use-gl=angle --use-angle=swiftshader
```

### Fix

Replace `SocialClubHelper.exe` with a tiny shim that rewrites the raw command line, then launches the original helper renamed as `SocialClubHelper_real.exe`.

Build the shim:

```bash
x86_64-w64-mingw32-gcc -O2 -municode -mwindows \
  src/socialclubhelper-shim.c \
  -o SocialClubHelper.exe
```

Install it with the game and all bottle processes closed:

```bash
SCDIR="/path/to/bottle/drive_c/Program Files/Rockstar Games/Social Club"

mv "$SCDIR/SocialClubHelper.exe" "$SCDIR/SocialClubHelper_real.exe"
cp SocialClubHelper.exe "$SCDIR/SocialClubHelper.exe"
```

If Rockstar updates Social Club, it may overwrite the shim. If the blank launcher returns, check whether `SocialClubHelper_real.exe` still exists and re-apply the shim after preserving the newly updated real binary.

Validation signs:

```text
launcher state reaches Active
CEF child processes include --use-gl=angle --use-angle=swiftshader
chrome_debug.log no longer floods NOTREACHED from gl_factory_win.cc
the Rockstar sign-in form renders
```

## 3. Bottle environment tuning

Use D3DMetal and choose one Wine synchronization primitive. The tested preference is ESync because it is the community default for this title, ran cooler in reports, and avoids the MSync memory-growth concern.

Example `[EnvironmentVariables]`:

```text
"CX_GRAPHICS_BACKEND" = "d3dmetal"
"WINEMSYNC" = "0"
"WINEESYNC" = "1"
"MTL_HUD_ENABLED" = "1"
```

Notes:

- Close the game, Steam, Rockstar Launcher, and bottle processes before editing `cxbottle.conf`. Environment variables are read at process launch.
- Set both `WINEMSYNC` and `WINEESYNC` explicitly during tests so the active primitive is unambiguous.
- `MTL_HUD_ENABLED=1` enables Apple's Metal HUD overlay, which is useful for FPS and frame-time checks.
- macOS may block CrossOver from rewriting bottle files on an external USB volume. If launches fail intermittently with `Operation not permitted` around `cxbottle.conf`, grant CrossOver Full Disk Access in macOS Privacy & Security settings.

## 4. Steam-aware launcher

The script in `scripts/launch-rdr2-crossover.sh` does four things:

1. Verifies the game drive, bottle, and CrossOver CLI are present.
2. Starts Steam silently in the bottle if it is not already alive.
3. Detects login state by comparing the newest `Logged On` and `Logged Off` line positions in Steam's `connection_log.txt`.
4. Starts `PlayRDR2.exe`, with an auto-continue dialog if Steam login detection lags.

The important part is the login check. A simple `tail -3 | grep "Logged On"` is brittle because Steam can log on, then immediately append housekeeping lines. The robust check asks whether the latest logged-on line is newer than the latest logged-off line.

Configure before use:

```bash
export GAME_DRIVE="/path/to/your/game-drive"
export CX_BOTTLE_NAME="rdr2-cx"
./scripts/launch-rdr2-crossover.sh
```

## 5. In-game performance settings

RDR2 may fall back to `kSettingsConfig_Safe` because the D3DMetal-virtualized GPU reports as a compatibility device instead of a recognized GPU. That safe fallback leaves the game at very low settings, often 1280x720, with FSR disabled.

Manually build a preset instead of trusting auto-detect.

### Balanced 1440p preset

```text
Resolution:             2560 x 1440
Display mode:           Borderless fullscreen
FSR 2:                  Quality
TAA:                    Medium or High
MSAA:                   Off
Texture Quality:        Ultra
Anisotropic Filtering:  16x
Lighting Quality:       Medium
Global Illumination:    Medium or High
Shadow Quality:         Medium
Far Shadow Quality:     Medium
SSAO:                   Medium
Reflection Quality:     Low or Medium
Reflection MSAA:        Off
Mirror Quality:         Low
Water Quality:          Medium
Water Physics:          Low or Medium
Volumetrics:            Medium
Volumetric Raymarch:    Default or clamped
Particle Quality:       High
Tessellation:           Low
Tree Tessellation:      Off
Grass and Fur:          Medium
TAA Sharpening:         0.5 to 0.7
VSync:                  On
```

### Performance preset

Use this for Saint Denis, Valentine, or any route where frame-time spikes matter more than visual quality:

```text
FSR 2:                  Balanced
Lighting Quality:       Low
Water Quality:          Low
Volumetrics:            Low
Reflection Quality:     Low
SSAO:                   Low
Shadow Quality:         Low or Medium
Far Shadow Quality:     Low or Medium
Texture Quality:        Ultra
Anisotropic Filtering:  16x
```

Keep texture quality and anisotropic filtering high. On a 64 GB M1 Max, they carry a lot of perceived quality and are not the main bottleneck.

### Expensive settings to avoid

| Setting | Recommendation |
| --- | --- |
| MSAA | Off. Use TAA plus FSR 2 instead. |
| Reflection MSAA | Off. It multiplies an already expensive reflection path. |
| Water Physics Ultra | Avoid. Use Low or Medium. |
| Lighting Ultra | Avoid under translation. Medium is the practical baseline. |
| Near Volumetric Resolution | Low or Medium. |
| Volumetric Raymarch Unclamped | Off unless there is clear headroom. |
| Tree Tessellation | Off. |

FSR 2 Quality is the biggest single lever at 1440p. It renders internally around 1706x960 for a 2560x1440 output, which is a large workload reduction while preserving the target output resolution.

## 6. Host-side setup

Recommended before a long play session:

- Use AC power.
- Enable macOS High Power Mode on supported 16-inch MacBook Pro models.
- Quit browsers and GPU-heavy apps.
- Pause Time Machine and other heavy disk activity.
- Disable Spotlight indexing on the external game drive if it is causing streaming stutter.
- Consider playing on the built-in display instead of a high-resolution external ultrawide if WindowServer load is high.

## 7. Controller

A DualShock 4 works over USB through Wine's HID to XInput passthrough. Connect it before launching the bottle. The game may show Xbox button prompts; input still works.

## 8. Shader stutter

D3DMetal compiles shaders on first encounter. Expect one-time hitches when visiting new areas, weather, and lighting combinations. After choosing a preset, ride through a varied route once before judging final smoothness.

## 9. Known gotchas

| Gotcha | Fix |
| --- | --- |
| Rockstar launcher blank sign-in window | Apply the `SocialClubHelper.exe` argv shim. |
| Shim disappears after Rockstar update | Preserve the updated real helper as `SocialClubHelper_real.exe`, then re-copy the shim. |
| CrossOver cannot write bottle config on external drive | Grant CrossOver Full Disk Access. |
| Steam login check says offline while Steam is usable | Use latest `Logged On` vs latest `Logged Off`, not a short tail check. |
| MSync vs ESync winner is unclear | Use ESync by default, then A/B with Metal HUD and powermetrics if needed. |
| First 20 minutes feel worse than later | Shader cache warming is expected. |

## Sources and credits

- CodeWeavers CrossOver documentation and support forums for D3DMetal, ESync/MSync, and CrossOver advanced settings: <https://support.codeweavers.com/en_US/miscellanous/advanced-settings-in-crossover-mac>
- AppleGamingWiki Game Porting Toolkit notes for the D3DMetal/Wine architecture: <https://www.applegamingwiki.com/wiki/Game_Porting_Toolkit>
- MacGamingDB community compatibility reports for RDR2 on Apple Silicon: <https://macgamingdb.app/games/1174180>
- AMD GPUOpen FSR 2 documentation for quality-mode scale factors: <https://gpuopen.com/fidelityfx-superresolution-2/>
- PC RDR2 graphics-setting benchmark guides from Switchblade Gaming, PC Gamer, Tom's Hardware, Shacknews, and Attack of the Fanboy for relative setting costs.
- r/macgaming and CodeWeavers forum reports for RDR2-specific CrossOver tuning experiences.
