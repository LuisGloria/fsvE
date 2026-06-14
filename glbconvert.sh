#!/bin/bash
# Converts IBM*.fbx -> IBM*.glb using assimp CLI
# Run once from the build/ directory: bash convert_models.sh
# Requires: assimp (pacman -S assimp / apt install assimp-utils)

set -e
cd "$(dirname "$0")"

if ! command -v assimp &>/dev/null; then
    echo "assimp CLI not found. Install with:"
    echo "  Arch:   sudo pacman -S assimp"
    echo "  Ubuntu: sudo apt install assimp-utils"
    exit 1
fi

for fbx in models/IBM1401.fbx models/IBM1311.fbx models/IBM2314.fbx; do
    glb="${fbx%.fbx}.glb"
    echo "Converting $fbx -> $glb"
    assimp export "$fbx" "$glb"
done

echo "Done. GLB files written to models/"
