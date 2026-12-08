# Crazy Taxi PSP

An original, homebrew 3D driving prototype for PlayStation Portable.

This is a clean-room arcade taxi-driving project. It does not contain Sega's game code, original proprietary assets, or music.

## Current prototype

- PSP GU/GUM 3D rendering setup
- Low-poly taxi body and roof
- Chase camera
- Accelerate, brake, and steering controls
- Procedurally drawn road, lane markings, sidewalks, and a repeating low-poly building block
- GitHub Actions workflow for PSPDEV builds

## Build

Install the PSPDEV toolchain and set `PSPSDK`, then run:

```sh
make
```

The build produces `EBOOT.PBP`. Copy the project folder containing it to:

```
/PSP/GAME/CRAZYTX/
```

Launch **Crazy Taxi PSP Prototype** from Game > Memory Stick.

A GitHub Actions build is also configured. Its EBOOT artifact will be available after a successful workflow run.

## Controls

- D-pad left/right: steer
- D-pad up: accelerate
- D-pad down: brake/reverse
- START: exit

## Roadmap

1. Stabilize the render loop and validate on real PSP hardware
2. Improve taxi model, wheels, and handling
3. Expand the city into connected streets and intersections
4. Add passenger pickup/drop-off gameplay
5. Add traffic, timer, score, and menus
6. Profile and optimize for PSP Street (E1008)

Target display: 480x272. Initial performance goal: 30 FPS, to be measured on hardware.

## Status

Early prototype. The code has been committed, but it has not yet been compiled or tested on a physical PSP.