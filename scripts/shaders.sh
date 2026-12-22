#!/bin/sh
# Run from Premake's prebuild step so editing only a shader is enough to rebuild.
set -eu

cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
destination="bin/$1/shaders"

for source in shaders/*; do
    [ -d "$source" ] || continue

    backend=${source##*/}
    output="$destination/$backend"
    mkdir -p "$output"

    if [ "$backend" = vulkan ]; then
        for file in "$source"/*.vert "$source"/*.frag; do
            [ -f "$file" ] || continue
            target="$output/${file##*/}.spv"

            if [ ! -f "$target" ] || [ "$file" -nt "$target" ]; then
                glslangValidator --target-env vulkan1.3 -V "$file" -o "$target.tmp"
                mv "$target.tmp" "$target"
            fi
        done
    else
        # OpenGL and Metal compile source at launch, with diagnostics in the terminal.
        cp -R "$source/." "$output/"
    fi
done
