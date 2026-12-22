#!/bin/sh
# Keep the build system and clangd on the same configuration.
set -eu

cd "$(dirname "$0")/.."
. ./scripts/packages.sh

config=${1:-Debug}
case "$config" in
    Debug|Release) ;;
    *) echo "Expected Debug or Release" >&2; exit 2 ;;
esac

premake=tools/premake/premake5

install_premake() (
    version=5.0.0

    case "$(uname -sm)" in
        "Darwin arm64")
            platform=macosx
            digest=8952855a0d824f63ca22721f3f32ee947a4762c01008f9eddefeba133bafda0d
            ;;
        "Darwin x86_64")
            platform=macosx-x64
            digest=6005c5da9a76d980bcd13e1c9e0b0b04b53e07a39717137b2ee826429a6bda48
            ;;
        *)
            echo "This starter targets macOS" >&2
            exit 1
            ;;
    esac

    file="premake-$version-$platform.tar.gz"
    url="https://github.com/premake/premake-core/releases/download/v$version/$file"
    download "$url" "$cache/$file" "$digest"

    temp=$(mktemp -d "$cache/premake.XXXXXX")
    trap 'rm -rf "$temp"' EXIT

    mkdir -p tools/premake
    tar -xzf "$cache/$file" -C "$temp" premake5
    install -m 755 "$temp/premake5" "$premake"
)

if [ ! -x "$premake" ]; then
    install_premake
fi

./scripts/setup.sh

# The macOS loader checks for layer manifests beside the executable.
layers=vendor/vulkan-validationlayers/share/vulkan
if [ "$config" = Debug ] && [ -d "$layers/explicit_layer.d" ] &&
    [ ! -e bin/Debug/vulkan ] && [ ! -L bin/Debug/vulkan ]; then
    mkdir -p bin/Debug
    ln -s "../../$layers" bin/Debug/vulkan
fi

"$premake" gmake

"$premake" --implicit-includes=Off \
    --cc-config="$config" \
    --cc-output=compile_commands.json \
    compilecommands
