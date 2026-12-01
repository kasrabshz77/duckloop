#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if ! command -v brew >/dev/null 2>&1; then
  echo "Homebrew is required (https://brew.sh/)." >&2
  exit 1
fi
if ! brew list --versions glew >/dev/null 2>&1 || ! brew list --versions glm >/dev/null 2>&1; then
  echo "Install the dependencies: brew install glew glm" >&2
  exit 1
fi
if [ ! -s src/stb_image.h ]; then
  echo "Missing stb_image.h. Run the download command in README.md first." >&2
  exit 1
fi
GLEW="$(brew --prefix glew)"
GLM="$(brew --prefix glm)"
mkdir -p build
clang++ -std=c++17 -O2 -Wno-deprecated-declarations \
  -I"$GLEW/include" -I"$GLM/include" \
  src/main.cpp src/CubeMesh.cpp src/QuadMesh.cpp src/WaveMesh.cpp \
  -L"$GLEW/lib" -Wl,-rpath,"$GLEW/lib" -lGLEW \
  -framework OpenGL -framework GLUT -o build/duckloop
printf '\nBuild finished. Run from the project root with ./build/duckloop\n'
