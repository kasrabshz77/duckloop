# DuckLoop

![DuckLoop gameplay — animated targets, aiming, scoring and camera movement](docs/gameplay.gif)

An interactive 3D carnival arcade game built in **C++**, **OpenGL** and **GLSL**. Aim at moving duck targets, fire projectiles and explore the scene with an orbit camera.

DuckLoop combines real-time rendering, procedural geometry and mathematical animation with a playable target-shooting game.

## Features

- Five independently offset duck targets moving along a continuous parametric path.
- Interactive aiming, projectile movement, hit detection and target reset.
- Shader-based bullseyes, laser targeting, an in-world seven-segment display and a full-score HUD.
- Procedural wave geometry, textured surfaces and hierarchical 3D models.
- Orbit camera, zoom and animation controls.
- Gradient backdrop, a compact arcade interface and multisampling where supported.

## Controls

| Input | Action |
| --- | --- |
| Left mouse drag | Orbit the camera |
| Right mouse drag | Zoom |
| Left / right arrows | Rotate the launcher |
| Up / down arrows | Adjust launcher height |
| B | Fire a projectile |
| Space | Toggle target animation |
| F | Toggle squash animation |
| T | Toggle the trough |

Mouse-wheel zoom depends on the GLUT implementation.

## Build and run (macOS)

Requires a C++17 compiler, Apple Command Line Tools, Homebrew, GLEW and GLM. The renderer uses OpenGL's compatibility features and Apple's native GLUT framework.

```bash
xcode-select --install # only if Command Line Tools are missing
brew install glew glm
```

From the repository root:

```bash
curl -fL https://raw.githubusercontent.com/nothings/stb/master/stb_image.h -o src/stb_image.h
bash build_macos.sh
./build/duckloop
```

Run the executable from the repository root so it can locate the shaders and textures. The build script targets macOS; other platforms are not currently verified.

## Implementation

| Component | Role |
| --- | --- |
| `src/main.cpp` | Scene rendering, input, animation, game state and collisions |
| `src/CubeMesh.*` | Cube geometry and material rendering |
| `src/QuadMesh.*` | Ground geometry and mesh rendering |
| `src/WaveMesh.*` | Procedural wave geometry and GPU buffers |
| `shaders/` | GLSL rendering for the ground, targets, laser and scoreboard |
| `textures/` | Ground and booth surface textures |

## Gameplay screenshots

| Angled camera | Front view |
| --- | --- |
| ![Angled gameplay view](docs/gameplay.png) | ![Front gameplay view](docs/gameplay-front.png) |

## Dependencies and credits

- [GLEW](https://glew.sourceforge.net/): OpenGL extension loading.
- [GLM](https://github.com/g-truc/glm): graphics mathematics.
- [stb_image](https://github.com/nothings/stb): image decoding; obtained separately during setup.
- `Vectors.h`: Song Ho Ahn; original copyright and author notice retained.

Third-party components remain subject to their respective terms. No repository-wide open-source license is asserted.
