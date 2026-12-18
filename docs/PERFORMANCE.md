# Sky Fury — performance measurements

No device or emulator performance result has been measured yet. This file will be updated only with reproducible measurements.

## Targets (not results)
- Mid-range Snapdragon 7-series class, Medium tier, 60 FPS target.
- Memory below 2.5 GB.
- 30-minute play without crashes or thermal runaway.
- Adaptive render scale and pooled/sleeping debris.

## Measurements
| Test | Device / runner | Tier | FPS | Memory | Duration | Result |
|---|---|---|---|---|---|---|
| Not run | — | — | — | — | — | Pending |

## Instrumentation
The game samples `Performance.TIME_FPS`, static memory, render scale, quality, and debris count every five seconds and writes `user://performance.json`. Android thermal state is exposed through the Kotlin plugin. These are instrumentation values, not proof of device compliance.
