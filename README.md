# Tracer — Real-Time CPU Ray Tracer

A minimal real-time ray tracer written in C with SDL3. Renders a lit sphere on a checkerboard ground plane with Blinn-Phong specular highlights, soft shadows, and an orbit camera — all on the CPU at 60 FPS.

## Features

- Real-time ray-sphere & ray-plane intersection
- Blinn-Phong lighting (ambient + diffuse + specular)
- Soft shadows via shadow rays
- Orbit camera (A/D keys)
- Fully controllable sphere (arrow keys + Space/Shift)
- Checkerboard ground plane
- Gamma correction
- FPS counter overlay
- OpenMP parallelized pixel loop
- Streaming texture rendering (1 GPU draw call per frame)
- Gamma correction via LUT (fast lookup, no powf)
- Dirty flag rendering (idle CPU drops to ~0%)
- Cached FPS overlay texture
- SIMD vectorized pixel loop

## Controls

| Key | Action |
|---|---|
| Arrow keys | Move sphere up/down/left/right |
| Space / LShift | Move sphere forward/backward |
| A / D | Orbit camera around sphere |
| Esc | Quit |

## Dependencies

- SDL3
- SDL3_ttf
- GCC with OpenMP support (libgomp)

On Arch Linux:
```
sudo pacman -S sdl3 sdl3_ttf gcc
```

## Build & Run

```
make
make run
```

Or manually:
```
gcc -O3 -march=native -ffast-math -fopenmp main.c -o build/main -lSDL3 -lSDL3_ttf -lm
./build/main
```

## How It Works

**Rendering pipeline:** For each pixel (900×900 = 810k), a ray is shot from the camera through that pixel into the scene. The closest intersection with the sphere or ground plane determines visibility. Color is computed using the Blinn-Phong lighting model with a single point light source.

**Performance:** The inner pixel loop is parallelized with OpenMP across all CPU cores. Instead of calling `SDL_RenderPoint` 810k times per frame (which destroys GPU performance), the scene is rendered into a streaming texture's pixel buffer in memory and uploaded in a single `SDL_RenderTexture` call, idle frames skip rendering entirely thanks to the dirty flag

**Ray tracing math:** Ray-sphere intersection is solved via the quadratic formula. Diffuse lighting uses Lambert's cosine law (`dot(normal, lightDir)`). Specular highlights use the Blinn-Phong half-vector approximation with a configurable shininess exponent. Shadow rays check for occlusion between each ground pixel and the light source.

## Acknowledgments

Inspired by Peter Shirley's *Ray Tracing in One Weekend* and built on SDL3.
