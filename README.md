# Crazy Taxi PSP

An original, homebrew 3D driving prototype for the PlayStation Portable.

This repository is a clean-room prototype inspired by arcade-style taxi driving. It does not include Sega/Crazy Taxi game code, assets, music, or trademarks beyond the project name used to identify the fan project.

## Current milestone

- PSP homebrew application entry point
- 480x272 display setup using PSP GU/GUM
- Basic 3D road and placeholder taxi geometry
- Analog-stick / D-pad driving prototype
- Makefile for PSPDEV SDK

## Build

Install the PSPDEV toolchain and set `PSPSDK`, then run:

```sh
make
```

The build should produce `EBOOT.PBP`. Copy the resulting build folder to:

```
/PSP/GAME/CRAZYTX/
```

Then launch **Crazy Taxi PSP** from Game > Memory Stick.

## Controls (prototype)

- D-pad left/right: steer
- D-pad up/down: accelerate / brake
- Analog stick: steer and throttle (where supported)
- START: exit

## Roadmap

1. Stable 3D scene and vehicle controls
2. Chase camera and vehicle handling
3. Modular city blocks, roads, and buildings
4. Passenger pickup/drop-off gameplay
5. Traffic, timer, score, and menus
6. Performance profiling on real PSP hardware

Target hardware: PSP Street (E1008). Initial performance target: 30 FPS, subject to profiling.

## Notes

This is an early prototype, not a finished game. The first build is intended to validate the PSP graphics and input pipeline before adding a full city.
