#!/bin/sh
# Restore the libraries selected for this workspace.
set -eu

cd "$(dirname "$0")/.."
. ./scripts/packages.sh
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
export HOMEBREW_NO_AUTO_UPDATE=1 HOMEBREW_NO_INSTALL_CLEANUP=1

need() {
    if ! command -v brew >/dev/null; then
        echo "Homebrew is required to install $*" >&2
        exit 1
    fi

    prefix=$(brew --prefix)

    for package in "$@"; do
        if [ ! -d "$prefix/opt/$package" ]; then
            brew install "$package"
        fi
    done
}

fetch() (
    repo=$1
    tag=$2
    digest=$3

    name=${repo##*/}
    archive="$cache/$name-$tag.tgz"

    # Leave an existing checkout intact, including local edits.
    if [ -d "vendor/$name" ]; then
        exit 0
    fi

    download "https://codeload.github.com/$repo/tar.gz/$tag" "$archive" "$digest"

    mkdir -p vendor
    stage=$(mktemp -d vendor/.fetch.XXXXXX)
    trap 'rm -rf "$stage"' EXIT

    tar xzf "$archive" -C "$stage" --strip-components 1
    mv "$stage" "vendor/$name"
)

# Project dependencies
need glfw
need vulkan-headers vulkan-loader molten-vk glslang
need qtbase
fetch charles-lunarg/vk-bootstrap v1.4.321 4d4d03523822dd684239cce45a48a14f1c4f653c870e0982ebf09d9cea3299e4
fetch ocornut/imgui v1.92.5 0eb50fe9aeba1a51f96b5843c7f630a32ed2e9362d693c61b87e4fa870cf826d
fetch gabime/spdlog v1.15.3 15a04e69c222eb6c01094b5c7ff8a249b36bb22788d72519646fb85feb267e67
fetch g-truc/glm 1.0.1 9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
fetch nlohmann/json v3.12.0 4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187
fetch nothings/stb 21866938dc8288aec83f31bb02e655a0d3847cd7 53acae7521c3456309e5ca44a738819040e2c458b1a8e808d2950abbea5e146c
