# ESync vs MSync A/B plan

RDR2 under CrossOver and D3DMetal is usually GPU-bound, so ESync vs MSync may not show a clean average-FPS difference. Decide on sustained thermals, frame-time spike density, and traversal smoothness rather than a single stationary FPS sample.

## Variants

### A - MSync baseline plus Metal HUD

```text
[EnvironmentVariables]
"CX_GRAPHICS_BACKEND" = "d3dmetal"
"WINEMSYNC" = "1"
"WINEESYNC" = "0"
"MTL_HUD_ENABLED" = "1"
```

### B - ESync plus Metal HUD

```text
[EnvironmentVariables]
"CX_GRAPHICS_BACKEND" = "d3dmetal"
"WINEMSYNC" = "0"
"WINEESYNC" = "1"
"MTL_HUD_ENABLED" = "1"
```

## Rules

- Close the game, Steam, Rockstar Launcher, and the bottle before editing `cxbottle.conf`.
- Set both sync keys explicitly so there is no ambiguity about which primitive won.
- Pre-warm the test route once before recording results.
- Use the same save, route, time-of-day as closely as practical, and camera behavior.

## Test shape

Run short counterbalanced reps:

```text
A: 6-8 minutes
B: 6-8 minutes
A: 6-8 minutes
```

Measure:

```bash
sudo powermetrics --samplers smc,gpu_power -i1000 -n 30
```

Record:

| Metric | Why it matters |
| --- | --- |
| GPU temperature | Sustained sessions are thermal-limited before they are peak-FPS-limited. |
| GPU frequency and throttle residency | Shows whether one primitive loses sustained headroom. |
| Metal HUD frame-time graph | Spike density is more useful than an instantaneous FPS number. |
| Traversal stutter | Fast horse travel and city entry expose sync and streaming issues. |
| Memory growth over a long session | Relevant if testing MSync for more than an hour. |

## Practical default

Start with ESync. Fall back to MSync only if ESync shows a specific regression in your route. The full A/B/A is confirmation, not a prerequisite to playing.
