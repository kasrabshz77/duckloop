# Carnival A2 — recovery copy

Private working copy reconstructed from VS Code local-history snapshots and the original A1 archive. This is not a verified copy of the original submitted ZIP.

## Build on macOS

Use Apple Command Line Tools (install with `xcode-select --install` if needed) and Homebrew. From this folder:

```sh
brew install glew glm
curl -fL https://raw.githubusercontent.com/nothings/stb/master/stb_image.h -o src/stb_image.h
bash build_macos.sh
./build/carnival
```

The image loader is obtained from the original [stb project](https://github.com/nothings/stb). It is not bundled because it was missing from both archives and could not be downloaded in the recovery environment. The upstream header contains its license notice. Use the project root as the working directory so the game can locate its `textures/` and `shaders/` folders.

## Controls (original README)

- Left mouse drag: orbit camera.
- Right mouse drag: zoom. Scroll support may depend on the GLUT implementation; native Apple GLUT does not register a wheel callback here.
- Arrow keys: aim.
- B: fire.

## Recovery notes

- Recovered `main.cpp` and all mesh implementation/header snapshots unchanged except for removal of an unused FreeGLUT include in `CubeMesh.cpp`, for consistency with native macOS GLUT. No gameplay logic was rewritten.
- Copied `Vectors.h` from A1; its original author notice remains intact. Verify permission to redistribute course-provided code and headers before publishing to GitHub.
- Moved `shaders:target.vert` to `shaders/target.vert` and renamed `shaders/target.frag.cpp` to `shaders/target.frag`. Other active shaders are unchanged.
- Added three newly generated substitute textures. Their visual appearance is not a recovery of the original assets.
- Kept the original recovered README as `README_original.txt` and the older root-level ground shader snapshots under `recovery_archive/` for reference.
- `build_macos.sh` is a newly provided build helper; it is not part of the original submission.
- No original video, original textures, final ZIP checksum or macOS build/run validation was available. Test the application before treating this as fully restored.
